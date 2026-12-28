#include "read_config.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctype.h>

#include "global_types.h"
#include "engine_support.h"
#include "../portability/OpenXRDevice.h"
#include <filesystem>
#include <stdio.h>
#include <stdlib.h>

#ifdef _MSC_VER
    #include <direct.h>  
    #include <io.h>  
    #include <windows.h>
    #include "../portability/dirent-x.h"
#else
    #include "dirent.h"
#endif

#include "../portability/port_filesystem.h"
#include "../portability/port_sdl_sound.h"
#include "../portability/port_time.h"

GamePaths magicCarpetPaths = { "MC1/CARPET.CD", "MC1/CD_Files" };
GamePaths hiddenWorldsPaths = { "MC1/CARPET.CD", "MC1/CD_Files" };
Mc1GraphicsUses magicCarpetUses;
Mc1GraphicsUses hiddenWorldsUses;
std::string magicCarpetHighResGraphicsFolder = "MC1/graphics/high-res";
std::string hiddenWorldsHighResGraphicsFolder = "MC1/graphics/high-res";
std::string magicCarpetFixedMenuGraphicsFolder = "MC1/graphics/fixed/menu";
std::string hiddenWorldsFixedMenuGraphicsFolder = "MC1/graphics/fixed/menu";

// the folders of a game from the "paths" of the config, the defaults for the folders it leaves out (e.g. a version 1.0 config)
static void SetGamePaths(GamePaths& paths, const Config::Settings::Paths& configPaths, const char* name)
{
	const std::string gameFolder = configPaths.Get(name, Config::Settings::PathKey::GameFolder);
	const std::string cdFolder = configPaths.Get(name, Config::Settings::PathKey::CdFolder);
	if (!gameFolder.empty())
		paths.m_GameFolder = gameFolder;
	if (!cdFolder.empty())
		paths.m_CdFolder = cdFolder;
}

int config_skip_screen;
int texturepixels = 32;
std::string gameLanguage;
int maxGameFps = 20; // all the games (MC2, MC1 and Hidden Worlds)
int mc1EntityLimit = 32767;
bool mc1SpellMenu = true;
bool mc1FollowFix = true;
bool mc1Enhanced = true;
bool mc1FarActive = true;
bool mc1FarReflectionsOption = true;
bool mc1MapEdgeFlags = false;
bool mc1MapDiscs = true;
bool mc2MapEdgeFlags = false;
bool mc2MapDiscs = false;
bool mc2LargeMapScreen = false;
bool mc1ContinuousManaBars = true;
int menuFps = 30;
int displayIndex = 0;
int windowResWidth = 640;
int windowResHeight = 480;
int gameResWidth = 640;
int gameResHeight = 480;
int gameUiScale = 1;
int mapEntityScale = 1;
bool maintainAspectRatio = false;
bool startWindowed = false;
bool bigTextures = false;
bool bigSprites = false;
bool fixedMenuGraphics = false;
bool fixedTmaps = false;
bool extendedFonts = false;
bool sky = true;
bool reflections = false;
bool dynamicLighting = false;
int viewDistanceScale = 1;
float fogScale = 1.0f;
int interpolationFps = -1;
bool multiThreadedRender = false;
float sizePercentToThreadRender = 0;
float sizePercentToThreadRenderSprites = 0;
int numberOfRenderThreads = 0;
bool assignToSpecificCores = false;
bool bilinearFiltering = false;
int antiAliasing = 0;
bool lookingGlassEnabled = false;
int viewRows = 1;
int viewColumns = 1;
int viewSpacing = 8;
int viewConvergence = 0;
bool lookingGlassDisplay = false;
LookingGlassDevice lookingGlassDevice;
uint8_t anaglyphLeftColour[3] = { 255, 0, 0 };
uint8_t anaglyphRightColour[3] = { 0, 168, 168 };
float anaglyphGhostReduction = 0.1f;
bool openXREnabled = false;
int openXREyeSeparation = 10;
float openXREyeCentreOffset = 0.0f;
bool openXRSwapEyes = false;
float openXRHudDistance = 2.0f;
float openXRHudAngle = 40.0f;
float openXRCarpetHeight = 0.8f;
bool openGLRender = false;
bool invertYAxis = true;
bool invertXAxis = false;
float mouseScaleX = 1.0f;
float mouseScaleY = 1.0f;
bool disableLRButtonsMenuOpen = false;
bool disableLRKeyRoll = false;
UiElementLayout topBarLayout = { UiAlignment::Left };
UiElementLayout spellIconsLayout = { UiAlignment::Right };
UiElementLayout spellMenuLayout = { UiAlignment::Center };

gamepad_config_t gpc;
MouseInputMapping_t mouseMapping;
KeyboardInputMapping_t inputMapping;

UiAlignment ParseUiAlignment(std::string alignment, UiAlignment defaultAlignment)
{
	for (auto& c : alignment)
		c = (char)tolower((unsigned char)c);
	if (alignment == "left")
		return UiAlignment::Left;
	if (alignment == "center" || alignment == "centre")
		return UiAlignment::Center;
	if (alignment == "right")
		return UiAlignment::Right;
	return defaultAlignment;
}

UiElementLayout ReadUiElementLayout(const Config::Settings::UiElement& element, UiAlignment defaultAlignment)
{
	UiElementLayout layout;
	layout.alignment = ParseUiAlignment(element.m_Alignment, defaultAlignment);
	layout.marginX = element.m_MarginX;
	layout.marginY = element.m_MarginY;
	return layout;
}

// "#RRGGBB" (the # optional) to 0 - 255 per channel; false (rgb unchanged) if it isn't one
bool ParseHexColour(const std::string& text, uint8_t rgb[3])
{
	const size_t start = (!text.empty() && text[0] == '#') ? 1 : 0;
	if (text.size() != start + 6 || !std::all_of(text.begin() + start, text.end(), [](char c) { return std::isxdigit((unsigned char)c) != 0; }))
		return false;
	for (int channel = 0; channel < 3; channel++)
		rgb[channel] = (uint8_t)std::stoi(text.substr(start + 2 * channel, 2), nullptr, 16);
	return true;
}

std::string findConfigFile() {
	// find location of Config and read it
	std::vector<std::string> config_locations;
	if (CommandLineParams.GetConfigFilePath().length() > 0) {
		config_locations.push_back(CommandLineParams.GetConfigFilePath());
	}
	else {
#if defined(__linux__) || defined(__APPLE__)
		auto env_home_dir = std::getenv("HOME");
		auto env_xdg_config_home_dir = std::getenv("XDG_CONFIG_HOME");
		std::filesystem::path home_dir;
		std::filesystem::path xdg_config_home_dir;
		if (env_home_dir) home_dir = env_home_dir;
		if (env_xdg_config_home_dir) xdg_config_home_dir = env_xdg_config_home_dir;

		if (std::filesystem::exists(xdg_config_home_dir)) {
			config_locations.emplace_back(xdg_config_home_dir / "remc2" / "config.json");
		}
		if (std::filesystem::exists(home_dir)) {
			config_locations.emplace_back(home_dir / ".config" / "remc2" / "config.json");
		}
#else //__linux__
		auto home_drive = std::getenv("HOMEDRIVE");
		auto home_path = std::getenv("HOMEPATH");
		if (home_drive && home_path) {
			std::string home_dir = std::string(home_drive) + "/" + std::string(home_path);
			config_locations.push_back(home_dir + "/remc2/config.json");
		}
#endif //__linux__
		config_locations.push_back(get_exe_path() + "/config.json");
	}
	std::string configfile;
	// first location at which an configfile can be found is chosen
	for (auto configfile_location: config_locations) {
		if (std::filesystem::exists(configfile_location)) {
			configfile = configfile_location;
			break;
		}
	}

	return configfile;
}

std::vector<Maths::Zone> ReadZones(std::vector<Maths::Zone> zonesArray) {

	std::vector<Maths::Zone> zones;

	for (int i = 0; i < zonesArray.size(); i++) // Uses SizeType instead of size_t
	{
		zones.push_back(Maths::Zone{ zonesArray[i].m_xStart, zonesArray[i].m_xEnd, zonesArray[i].m_factor });
	}
	return zones;
}

void SaveGameLanguage(const std::string& code)
{
	if (code == gameLanguage || PackedGameData() || CommandLineParams.DoTestRegression())
		return;
	gameLanguage = code;
	const std::string configFilePath = findConfigFile();
	if (configFilePath.empty())
		return;
	try
	{
		Config config(configFilePath);
		auto game = config.GetSettingsFromDoc().m_Game;
		game.m_Language = code;
		config.SaveGameToDoc(game);
		if (config.SaveToFile())
			return;
	}
	catch (const std::exception&)
	{
	}
	Logger->warn("The language could not be saved to {}", configFilePath);
}

bool SetConfig() {
	uint8_t gp_temp;
	std::string configFilePath = findConfigFile();
	if (std::filesystem::exists(configFilePath)) {
		if (CommandLineParams.DoShowDebugMessages1())
			std::cout << "Using Config File: " << configFilePath << "\n";
	}
	else {
		if (CommandLineParams.DoShowDebugMessages1())
			std::cout << "Config File cannot be found... Exiting\n";
#ifndef __ANDROID__
		throw std::invalid_argument("Config.json not found!");
#endif
		return false;
	}

	auto config = Config(configFilePath);
	auto settingsValue = config.GetSettingsFromDoc();

	//Game
	gameLanguage = settingsValue.m_Game.m_Language;
	maxGameFps = settingsValue.m_Game.m_MaxGameFps;
	menuFps = settingsValue.m_Game.m_MenuFps;
	mc1EntityLimit = settingsValue.m_Game.m_Mc1EntityLimit;
	mc1SpellMenu = settingsValue.m_Game.m_Mc1SpellMenu;
	mc1FollowFix = settingsValue.m_Game.m_Mc1FollowFix;
	if (CommandLineParams.GetMc1FollowFix() >= 0)
		mc1FollowFix = CommandLineParams.GetMc1FollowFix() != 0; // --mc1_follow_fix / --no_mc1_follow_fix
	mc1Enhanced = settingsValue.m_Game.m_Mc1Enhanced;
	mc1FarActive = settingsValue.m_Game.m_Mc1FarActive;
	mc1FarReflectionsOption = settingsValue.m_Game.m_Mc1FarReflections;
	mc1MapEdgeFlags = settingsValue.m_Game.m_Mc1MapEdgeFlags;
	mc1MapDiscs = settingsValue.m_Game.m_Mc1MapDiscs;
	mc2MapEdgeFlags = settingsValue.m_Game.m_Mc2MapEdgeFlags;
	mc2MapDiscs = settingsValue.m_Game.m_Mc2MapDiscs;
	mc2LargeMapScreen = settingsValue.m_Game.m_Mc2LargeMapScreen;
	mc1ContinuousManaBars = settingsValue.m_Game.m_Mc1ContinuousManaBars;
	if (settingsValue.m_Game.m_SkipIntro)
		config_skip_screen = 1;
	else
		config_skip_screen = 0;

	//Path
	using GameName = Config::Settings::GameName;
	using PathKey = Config::Settings::PathKey;
	gameFolder = settingsValue.m_Paths.Get(GameName::MagicCarpet2, PathKey::GameFolder);
	cdFolder = settingsValue.m_Paths.Get(GameName::MagicCarpet2, PathKey::CdFolder);
	SetGamePaths(magicCarpetPaths, settingsValue.m_Paths, GameName::MagicCarpet);
	SetGamePaths(hiddenWorldsPaths, settingsValue.m_Paths, GameName::HiddenWorlds);
	const auto& soundPaths = settingsValue.m_Sound.m_Paths;
	const auto& graphicsPaths = settingsValue.m_Graphics.m_GameDetail.m_Paths;

	//Sound
	hqsound = settingsValue.m_Sound.m_HqSound;
	fixspeedsound = settingsValue.m_Sound.m_FixSpeedSound;
	autoShowObjectivesForForeignLanguages = settingsValue.m_Sound.m_AutoShowObjectivesForForeignLanguages;

	dlcSpeechVolume = std::clamp(settingsValue.m_Sound.m_DlcSpeechVolume, 10, 250);

	musicType = settingsValue.m_Sound.m_MusicType;
	const char* soundGame = CommandLineParams.GetGameType() == GameType::MC2 ? GameName::MagicCarpet2
		: CommandLineParams.GetGameType() == GameType::MC1HW ? GameName::HiddenWorlds : GameName::MagicCarpet;
	auto soundPath = [&](const char* key) {
		const std::string value = soundPaths.Get(soundGame, key);
		return value.empty() ? Config::DefaultSoundPath(soundGame, key) : value;
	};
	strcpy(oggmusicFolder, soundPath(PathKey::OggFolder).c_str());

	if (musicType.compare("ogg") == 0)
	{
		oggmusic = true;
		hqsound = true;
		oggmusicalternative = settingsValue.m_Sound.m_OggMusicAlternative;
	}
	else if(musicType.compare("awe32") == 0)
	{
		awe32Music = true;
		hqsound = true;
		awe32RomFolder = soundPath(PathKey::Awe32RomFolder);
		useMagicCarpet1Music = settingsValue.m_Sound.m_UseMagicCarpet1Music;
		awe32GmIntroMusic = settingsValue.m_Sound.m_Awe32GmIntroMusic;
		awe32BufferMs = settingsValue.m_Sound.m_Awe32BufferMs;
	}
	else
		oggmusic = false;

	if (settingsValue.m_Sound.m_MaxSimultaniousSounds > 10)
		maxSimultaniousSounds = settingsValue.m_Sound.m_MaxSimultaniousSounds;
	// MC1 mixes the 32 sample voices of HMI
	if (CommandLineParams.GetGameType() != GameType::MC2 && maxSimultaniousSounds < 32)
		maxSimultaniousSounds = 32;

	strcpy(speechFolder, soundPaths.Get(GameName::MagicCarpet2, PathKey::SpeechFolder).c_str());

	//Graphics
	displayIndex = settingsValue.m_Graphics.m_DisplayIndex;
	windowResWidth = settingsValue.m_Graphics.m_WindowResWidth;
	windowResHeight = settingsValue.m_Graphics.m_WindowResHeight;
	if (windowResWidth < 640 || windowResHeight < 480)
	{
		windowResWidth = 640;
		windowResHeight = 480;
	}
	maintainAspectRatio = settingsValue.m_Graphics.m_MaintainAspectRatio;
	startWindowed = settingsValue.m_Graphics.m_StartWindowed;
	gameResWidth = settingsValue.m_Graphics.m_GameDetail.m_GameResWidth;
	gameResHeight = settingsValue.m_Graphics.m_GameDetail.m_GameResHeight;

	// Looking Glass (hardware renderer only): the game runs at the cell size (menus, UI and each view) and the window
	// shows the whole quilt of rows x columns cells
	const auto& lookingGlass = settingsValue.m_Graphics.m_Hardware.m_LookingGlass;
	lookingGlassEnabled = lookingGlass.m_Enabled && settingsValue.m_Graphics.m_Render == "HW";

	// Anaglyph lens colours (F11 in game); a colour that isn't "#RRGGBB" keeps red / cyan
	const auto& anaglyph = settingsValue.m_Graphics.m_Hardware.m_Anaglyph;
	if (!ParseHexColour(anaglyph.m_LeftColour, anaglyphLeftColour))
		Logger->warn("anaglyph leftColour '{}' isn't #RRGGBB: using red", anaglyph.m_LeftColour);
	if (!ParseHexColour(anaglyph.m_RightColour, anaglyphRightColour))
		Logger->warn("anaglyph rightColour '{}' isn't #RRGGBB: using #00A8A8", anaglyph.m_RightColour);
	anaglyphGhostReduction = std::clamp(anaglyph.m_GhostReduction, 0.0f, 0.5f);

	// A VR headset through OpenXR (hardware renderer only; Looking Glass wins if both are on)
	openXREnabled = settingsValue.m_Graphics.m_Hardware.m_OpenXR.m_Enabled && settingsValue.m_Graphics.m_Render == "HW"
		&& !lookingGlassEnabled;
	openXREyeSeparation = (std::max)(settingsValue.m_Graphics.m_Hardware.m_OpenXR.m_EyeSeparation, 0);
	openXREyeCentreOffset = std::clamp(settingsValue.m_Graphics.m_Hardware.m_OpenXR.m_EyeCentreOffset, -0.25f, 0.25f);
	openXRSwapEyes = settingsValue.m_Graphics.m_Hardware.m_OpenXR.m_SwapEyes;
	openXRHudDistance = std::clamp(settingsValue.m_Graphics.m_Hardware.m_OpenXR.m_HudDistance, 0.3f, 20.0f);
	openXRHudAngle = std::clamp(settingsValue.m_Graphics.m_Hardware.m_OpenXR.m_HudAngle, 20.0f, 120.0f);
	openXRCarpetHeight = std::clamp(settingsValue.m_Graphics.m_Hardware.m_OpenXR.m_CarpetHeight, 0.0f, 3.0f);
	if (openXREnabled)
	{
		// As with Looking Glass (the cell size): while a headset is found the game runs at the eye resolution, so the
		// views, the UI, the map and the menus are laid out for the eye rather than stretched into it. The configured
		// eyeWidth x eyeHeight, or the headset eye's shape at the in-game resolution's height
		const auto& openXR = settingsValue.m_Graphics.m_Hardware.m_OpenXR;
		const OpenXREyeSize eye = QueryOpenXREyeSize();
		if (!eye.found)
			Logger->info("OpenXR: no headset found, the game resolution stays {}x{}", gameResWidth, gameResHeight);
		else if (openXR.m_EyeWidth > 0 && openXR.m_EyeHeight > 0)
		{
			gameResWidth = openXR.m_EyeWidth;
			gameResHeight = openXR.m_EyeHeight;
			Logger->info("OpenXR: game resolution {}x{} (eyeWidth, eyeHeight)", gameResWidth, gameResHeight);
			const double eyeAspect = (double)gameResWidth / gameResHeight;
			const double headsetAspect = (double)eye.width / eye.height;
			if (std::abs(eyeAspect - headsetAspect) > 0.01 * headsetAspect)
				Logger->warn("OpenXR: the eye resolution ({}x{}) is not the headset eye's shape ({}x{}), the view is stretched",
					gameResWidth, gameResHeight, eye.width, eye.height);
		}
		else
		{
			gameResWidth = (int)std::lround((double)gameResHeight * eye.width / eye.height) & ~7;
			Logger->info("OpenXR: game resolution {}x{}, the headset eye's shape ({}x{})", gameResWidth, gameResHeight, eye.width, eye.height);
		}
	}
	if (lookingGlassEnabled)
	{
		viewRows = std::clamp(lookingGlass.m_Rows, 1, MAX_VIEW_GRID);
		viewColumns = std::clamp(lookingGlass.m_Columns, 1, MAX_VIEW_GRID);
		viewSpacing = lookingGlass.m_ViewSpacing;
		viewConvergence = (std::max)(lookingGlass.m_Convergence, 0);
		gameResWidth = lookingGlass.m_CellWidth;
		gameResHeight = lookingGlass.m_CellHeight;
	}
	else
	{
		viewRows = 1;
		viewColumns = 1;
	}

	if (gameResWidth < 320 || gameResHeight < 200)
	{
		gameResWidth = 320;
		gameResHeight = 200;
	}
	if (static_cast<int64_t>(gameResWidth) * gameResHeight > static_cast<int64_t>(GAME_RES_MAX_WIDTH) * GAME_RES_MAX_HEIGHT)
	{
		gameResWidth = GAME_RES_MAX_WIDTH;
		gameResHeight = GAME_RES_MAX_HEIGHT;
	}
	lookingGlassDisplay = false;
	if (lookingGlassEnabled && lookingGlass.m_Display)
	{
		// The hologram: the window is the display (fullscreen on it), the quilt is interleaved into it
		lookingGlassDevice = QueryLookingGlassDevice(lookingGlass.m_BridgePath);
		lookingGlassDisplay = lookingGlassDevice.found;
		if (!lookingGlassDisplay)
			Logger->warn("Looking Glass: no display, showing the quilt in a window instead");
		else
		{
			const float cellAspect = (float)gameResWidth / (float)gameResHeight;
			const float displayAspect = (float)lookingGlassDevice.width / (float)lookingGlassDevice.height;
			if (std::abs(cellAspect - displayAspect) > 0.01f)
				Logger->warn("Looking Glass: the cells ({}x{}) are not the display's shape ({}x{}), the views are stretched",
					gameResWidth, gameResHeight, lookingGlassDevice.width, lookingGlassDevice.height);
		}
	}
	if (lookingGlassDisplay)
	{
		windowResWidth = lookingGlassDevice.width;
		windowResHeight = lookingGlassDevice.height;
	}
	else if (lookingGlassEnabled)
	{
		windowResWidth = gameResWidth * viewColumns;
		windowResHeight = gameResHeight * viewRows;
	}
	gameUiScale = settingsValue.m_Graphics.m_GameDetail.m_GameUiScale;
	if (gameUiScale < 1)
		gameUiScale = 1;
	if (gameUiScale > 8 || (640 * gameUiScale) > gameResWidth)
	{
		while (gameUiScale > 1 && (640 * gameUiScale) > gameResWidth)
		{
			gameUiScale--;
		}
	}
	mapEntityScale = std::clamp(settingsValue.m_Graphics.m_GameDetail.m_MapEntityScale, 1, 4);
	// whether each game uses its graphics folders: the enabled of its paths
	magicCarpetUses.m_HighResGraphics = graphicsPaths.IsEnabled(GameName::MagicCarpet, PathKey::HighResGraphicsFolder);
	magicCarpetUses.m_FixedMenuGraphics = graphicsPaths.IsEnabled(GameName::MagicCarpet, PathKey::FixedMenuGraphicsFolder);
	hiddenWorldsUses.m_HighResGraphics = graphicsPaths.IsEnabled(GameName::HiddenWorlds, PathKey::HighResGraphicsFolder);
	hiddenWorldsUses.m_FixedMenuGraphics = graphicsPaths.IsEnabled(GameName::HiddenWorlds, PathKey::FixedMenuGraphicsFolder);
	auto magicCarpet2Uses = [&](const char* key) { return graphicsPaths.IsEnabled(GameName::MagicCarpet2, key); };
	// MC1 / HW: their own folders (remc1 checks them when the game is chosen), the defaults when the config has none
	if (const std::string folder = graphicsPaths.Get(GameName::MagicCarpet, PathKey::HighResGraphicsFolder); !folder.empty())
		magicCarpetHighResGraphicsFolder = folder;
	if (const std::string folder = graphicsPaths.Get(GameName::HiddenWorlds, PathKey::HighResGraphicsFolder); !folder.empty())
		hiddenWorldsHighResGraphicsFolder = folder;
	if (const std::string folder = graphicsPaths.Get(GameName::MagicCarpet, PathKey::FixedMenuGraphicsFolder); !folder.empty())
		magicCarpetFixedMenuGraphicsFolder = folder;
	if (const std::string folder = graphicsPaths.Get(GameName::HiddenWorlds, PathKey::FixedMenuGraphicsFolder); !folder.empty())
		hiddenWorldsFixedMenuGraphicsFolder = folder;

	highResGraphicsFolder = graphicsPaths.Get(GameName::MagicCarpet2, PathKey::HighResGraphicsFolder);
	if (magicCarpet2Uses(PathKey::HighResGraphicsFolder) && strlen(highResGraphicsFolder.c_str()) > 0
		&& std::filesystem::is_directory(GetSubDirectoryPath(highResGraphicsFolder.c_str())))
	{
		bigSprites = true;
		bigTextures = true;
		texturepixels = 128;
	}
	else
	{
		texturepixels = 32;
	}

	fixedMenuGraphicsFolder = graphicsPaths.Get(GameName::MagicCarpet2, PathKey::FixedMenuGraphicsFolder);
	if (magicCarpet2Uses(PathKey::FixedMenuGraphicsFolder) && strlen(fixedMenuGraphicsFolder.c_str()) > 0
		&& std::filesystem::is_directory(GetSubDirectoryPath(fixedMenuGraphicsFolder.c_str())))
	{
		fixedMenuGraphics = true;
	}

	fixedTmapsFolder = graphicsPaths.Get(GameName::MagicCarpet2, PathKey::FixedTmapsFolder);
	if (magicCarpet2Uses(PathKey::FixedTmapsFolder) && strlen(fixedTmapsFolder.c_str()) > 0
		&& std::filesystem::is_directory(GetSubDirectoryPath(fixedTmapsFolder.c_str())))
	{
		fixedTmaps = true;
	}

	const std::string fontsFolder = graphicsPaths.Get(GameName::MagicCarpet2, PathKey::ExtendedFontsFolder);
	if (!fontsFolder.empty())
		extendedFontsFolder = fontsFolder; // else the default one, for Czech and Polish
	if (magicCarpet2Uses(PathKey::ExtendedFontsFolder) && !fontsFolder.empty()
		&& std::filesystem::is_directory(GetSubDirectoryPath(extendedFontsFolder.c_str())))
	{
		extendedFonts = true;
	}

	sky = settingsValue.m_Graphics.m_GameDetail.m_Sky;
	reflections = settingsValue.m_Graphics.m_GameDetail.m_Reflections;
	dynamicLighting = settingsValue.m_Graphics.m_GameDetail.m_DynamicLighting;
	if (settingsValue.m_Graphics.m_GameDetail.m_ViewDistanceScale > 0)
		viewDistanceScale = settingsValue.m_Graphics.m_GameDetail.m_ViewDistanceScale;
	if (settingsValue.m_Graphics.m_GameDetail.m_FogScale > 0)
		fogScale = settingsValue.m_Graphics.m_GameDetail.m_FogScale;
	interpolationFps = settingsValue.m_Graphics.m_GameDetail.m_InterpolationFps;
	m_render = settingsValue.m_Graphics.m_Render;
	bilinearFiltering = settingsValue.m_Graphics.m_Hardware.m_BilinearFiltering;
	antiAliasing = settingsValue.m_Graphics.m_Hardware.m_AntiAliasing;
	topBarLayout = ReadUiElementLayout(settingsValue.m_Graphics.m_InGameUi.m_TopBar, UiAlignment::Left);
	spellIconsLayout = ReadUiElementLayout(settingsValue.m_Graphics.m_InGameUi.m_SpellIcons, UiAlignment::Right);
	spellMenuLayout = ReadUiElementLayout(settingsValue.m_Graphics.m_InGameUi.m_SpellMenu, UiAlignment::Center);
	multiThreadedRender = settingsValue.m_Graphics.m_Threading.m_IsActive;
	sizePercentToThreadRender = settingsValue.m_Graphics.m_Threading.m_SizePercentToThreadRender;
	numberOfRenderThreads = settingsValue.m_Graphics.m_Threading.m_NumberOfRenderThreads;
	if (multiThreadedRender)
	{
		assignToSpecificCores = settingsValue.m_Graphics.m_Threading.m_AssignToSpecificCores;

		if (numberOfRenderThreads < 1)
		{
			numberOfRenderThreads = 1;
		}
	}
	else
	{
		numberOfRenderThreads = 0;
	}

	//Controls
	invertYAxis = settingsValue.m_Controls.m_Mouse.m_InvertYAxis;
	invertXAxis = settingsValue.m_Controls.m_Mouse.m_InvertXAxis;

	//Mouse
	mouseScaleX = settingsValue.m_Controls.m_Mouse.m_MouseScaleX;
	mouseScaleY = settingsValue.m_Controls.m_Mouse.m_MouseScaleY;
	disableLRButtonsMenuOpen = settingsValue.m_Controls.m_Mouse.m_DisableLRButtonsMenuOpen;
	mouseMapping.SpellLeft = settingsValue.m_Controls.m_Mouse.m_SpellLeft;
	mouseMapping.SpellRight = settingsValue.m_Controls.m_Mouse.m_SpellRight;
	mouseMapping.map = settingsValue.m_Controls.m_Mouse.m_Map;
	mouseMapping.SpellMenu = settingsValue.m_Controls.m_Mouse.m_SpellMenu;
	mouseMapping.SpellMenuMark = settingsValue.m_Controls.m_Mouse.m_SpellMenuMark;

	//Keyboard
	inputMapping.Forward = settingsValue.m_Controls.m_Keyboard.m_Forward;
	inputMapping.Backwards = settingsValue.m_Controls.m_Keyboard.m_Backwards;
	inputMapping.Left = settingsValue.m_Controls.m_Keyboard.m_Left;
	inputMapping.Right = settingsValue.m_Controls.m_Keyboard.m_Right;
	inputMapping.Map = settingsValue.m_Controls.m_Keyboard.m_Map;
	inputMapping.SpellMenu = settingsValue.m_Controls.m_Keyboard.m_SpellMenu;
	inputMapping.SpellMenuMark = settingsValue.m_Controls.m_Keyboard.m_SpellMenuMark;
	disableLRKeyRoll = settingsValue.m_Controls.m_Keyboard.m_DisableLRKeyRoll;

	gpc.axis_yaw = settingsValue.m_Controls.m_GamePad.m_AxisYaw;
	gpc.axis_pitch = settingsValue.m_Controls.m_GamePad.m_AxisPitch;
	gpc.axis_long = settingsValue.m_Controls.m_GamePad.m_AxisLong;
	gpc.axis_trans = settingsValue.m_Controls.m_GamePad.m_AxisTrans;
	gpc.axis_nav_ns = settingsValue.m_Controls.m_GamePad.m_AxisNavNs;
	gpc.axis_nav_ew = settingsValue.m_Controls.m_GamePad.m_AxisNavEw;
	gpc.axis_fire_R = settingsValue.m_Controls.m_GamePad.m_AxisFireR;
	gpc.axis_fire_L = settingsValue.m_Controls.m_GamePad.m_AxisFireL;

	gp_temp = settingsValue.m_Controls.m_GamePad.m_AxisYawInv;
	if (gpc.axis_yaw) {
		gpc.axis_yaw -= 1; // go back to SDL axis notation
		gpc.axis_yaw_conf = GAMEPAD_ITEM_ENABLED | (gp_temp ? GAMEPAD_AXIS_INVERTED : 0);
	}

	gp_temp = settingsValue.m_Controls.m_GamePad.m_AxisPitchInv;
	if (gpc.axis_pitch) {
		gpc.axis_pitch -= 1; // go back to SDL axis notation
		gpc.axis_pitch_conf = GAMEPAD_ITEM_ENABLED | (gp_temp ? GAMEPAD_AXIS_INVERTED : 0);
	}

	gp_temp = settingsValue.m_Controls.m_GamePad.m_AxisLongInv;
	if (gpc.axis_long) {
		gpc.axis_long -= 1; // go back to SDL axis notation
		gpc.axis_long_conf = GAMEPAD_ITEM_ENABLED | (gp_temp ? GAMEPAD_AXIS_INVERTED : 0);
	}

	gp_temp = settingsValue.m_Controls.m_GamePad.m_AxisTransInv;
	if (gpc.axis_trans) {
		gpc.axis_trans -= 1; // go back to SDL axis notation
		gpc.axis_trans_conf = GAMEPAD_ITEM_ENABLED | (gp_temp ? GAMEPAD_AXIS_INVERTED : 0);
	}

	gp_temp = settingsValue.m_Controls.m_GamePad.m_AxisNavNsInv;
	if (gpc.axis_nav_ns) {
		gpc.axis_nav_ns -= 1; // go back to SDL axis notation
		gpc.axis_nav_ns_conf = GAMEPAD_ITEM_ENABLED | (gp_temp ? GAMEPAD_AXIS_INVERTED : 0);
	}

	gp_temp = settingsValue.m_Controls.m_GamePad.m_AxisNavEwInv;
	if (gpc.axis_nav_ew) {
		gpc.axis_nav_ew -= 1; // go back to SDL axis notation
		gpc.axis_nav_ew_conf = GAMEPAD_ITEM_ENABLED | (gp_temp ? GAMEPAD_AXIS_INVERTED : 0);
	}

	if (gpc.axis_fire_R) {
		gpc.axis_fire_R -= 1; // go back to SDL axis notation
		gpc.axis_fire_R_conf = GAMEPAD_ITEM_ENABLED;
	}

	if (gpc.axis_fire_L) {
		gpc.axis_fire_L -= 1; // go back to SDL axis notation
		gpc.axis_fire_L_conf = GAMEPAD_ITEM_ENABLED;
	}

	gpc.controller_id = settingsValue.m_Controls.m_GamePad.m_ControllerId;
	gpc.button_fire_L = settingsValue.m_Controls.m_GamePad.m_ButtonFireL;
	gpc.button_fire_R = settingsValue.m_Controls.m_GamePad.m_ButtonFireR;
	gpc.button_spell = settingsValue.m_Controls.m_GamePad.m_ButtonSpell;
	gpc.button_minimap = settingsValue.m_Controls.m_GamePad.m_ButtonMiniMap;
	gpc.button_fwd = settingsValue.m_Controls.m_GamePad.m_ButtonFwd;
	gpc.button_back = settingsValue.m_Controls.m_GamePad.m_ButtonBack;
	gpc.button_pause_menu = settingsValue.m_Controls.m_GamePad.m_ButtonPauseMenu;
	gpc.button_esc = settingsValue.m_Controls.m_GamePad.m_ButtonEsc;
	gpc.button_menu_select = settingsValue.m_Controls.m_GamePad.m_ButtonMenuSelect;

	gpc.axis_yaw_sensitivity = ReadZones(settingsValue.m_Controls.m_GamePad.m_AxisYawSensitivity);
	gpc.axis_yaw_dead_zone = settingsValue.m_Controls.m_GamePad.m_AxisYawDeadZone;
	gpc.axis_pitch_sensitivity = ReadZones(settingsValue.m_Controls.m_GamePad.m_AxisPitchSensitivity);
	gpc.axis_pitch_dead_zone = settingsValue.m_Controls.m_GamePad.m_AxisPitchDeadZone;
	gpc.axis_long_dead_zone = settingsValue.m_Controls.m_GamePad.m_AxisLongDeadZone;
	gpc.axis_trans_dead_zone = settingsValue.m_Controls.m_GamePad.m_AxisTransDeadZone;

	gpc.axis_long_nav_dead_zone = settingsValue.m_Controls.m_GamePad.m_AxisLongNavDeadZone;
	gpc.axis_trans_nav_dead_zone = settingsValue.m_Controls.m_GamePad.m_AxisTransNavDeadZone;

	gpc.trigger_dead_zone = settingsValue.m_Controls.m_GamePad.m_TriggerDeadZone;

	gpc.hat_nav = settingsValue.m_Controls.m_GamePad.m_HatNav;
	gpc.hat_mov = settingsValue.m_Controls.m_GamePad.m_HatMov;

	gp_temp = settingsValue.m_Controls.m_GamePad.m_HatNavInv;
	if (gpc.hat_nav) {
		gpc.hat_nav -= 1; // go back to SDL axis notation
		gpc.hat_nav_conf = GAMEPAD_ITEM_ENABLED | (gp_temp ? GAMEPAD_AXIS_INVERTED : 0);
	}

	gp_temp = settingsValue.m_Controls.m_GamePad.m_HatMovInv;
	if (gpc.hat_mov) {
		gpc.hat_mov -= 1; // go back to SDL axis notation
		gpc.hat_mov_conf = GAMEPAD_ITEM_ENABLED | (gp_temp ? GAMEPAD_AXIS_INVERTED : 0);
	}

	gpc.haptic_enabled = settingsValue.m_Controls.m_GamePad.m_HapticEnabled;
	gpc.haptic_gain_max = settingsValue.m_Controls.m_GamePad.m_HapticMaxGain;

	return true;
};
