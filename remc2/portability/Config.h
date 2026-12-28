#pragma once
#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "../utilities/Maths.h"
#include "ConfigToSdlScancodeMapping.h"

using json = nlohmann::ordered_json;

// the languages of all the games: L<n>.TXT of Magic Carpet 2, the order of the language book of Magic Carpet 1 (0 - 3
// the original ones)
struct GameLanguage
{
	const char* m_Code; // "language" of config.json
	const char* m_Name;
	int m_Mc2;
	int m_Mc1;
};

inline constexpr GameLanguage GameLanguages[] = {
	{ "en", "English", 2, 0 }, { "fr", "French", 1, 1 }, { "de", "German", 3, 2 }, { "it", "Italian", 5, 3 },
	{ "es", "Spanish", 4, 4 }, { "sv", "Swedish", 6, 5 }, { "cs", "Czech", 7, 6 }, { "pl", "Polish", 8, 7 },
};

// "language": the game asks at the next start (empty: only without a language of its own)
inline constexpr const char* AskGameLanguage = "ask";

// nullptr when not known (or not chosen yet)
inline const GameLanguage* FindGameLanguage(const std::string& code)
{
	for (const GameLanguage& language : GameLanguages)
		if (code == language.m_Code)
			return &language;
	return nullptr;
}

class Config
{
private:
	ConfigToSdlScancode m_ConfigToSdlScancode;
	std::string m_FileName = "";
	json m_Document;

	std::string ReadStringValue(const json& settings, const char* name);
	int ReadIntValue(const json& settings, const char* name);
	float ReadFloatValue(const json& settings, const char* name);
	bool ReadBoolValue(const json& settings, const char* name);
	SDL_Scancode ReadKeyScancode(const json& settings, const char* name);
	std::string ReadFileToString(std::string fileName);
	void SetString(json& obj, const char* key, const std::string& value);
	void SetInt(json& obj, const char* key, int value);
	void SetFloat(json& obj, const char* key, float value);
	void SetBool(json& obj, const char* key, bool value);
	void SetZones(json& obj, const char* key,const std::vector<Maths::Zone>& zones);
	json& GetOrCreateActiveSettingsEntry();
	json& GetOrCreate(json& parent, const char* key);

public:

	// the version of the config file format ("version" of a settings entry)
	static constexpr const char* ConfigVersion = "3.0";

	struct Settings
	{
		// the names of the games, the "game" of a paths entry
		struct GameName
		{
			static constexpr const char* MagicCarpet = "MagicCarpet";
			static constexpr const char* HiddenWorlds = "HiddenWorlds";
			static constexpr const char* MagicCarpet2 = "MagicCarpet2";
		};

		// the names of the path entries
		struct PathKey
		{
			// "paths" of the settings entry
			static constexpr const char* GameFolder = "gameFolder";
			static constexpr const char* CdFolder = "cdFolder";
			// "paths" of sound
			static constexpr const char* SpeechFolder = "speechFolder";
			static constexpr const char* OggFolder = "oggFolder";
			static constexpr const char* Awe32RomFolder = "awe32RomFolder";
			// "paths" of graphics.gameDetail
			static constexpr const char* HighResGraphicsFolder = "highResGraphicsFolder";
			static constexpr const char* FixedMenuGraphicsFolder = "fixedMenuGraphicsFolder";
			static constexpr const char* FixedTmapsFolder = "fixedTmapsFolder";
			static constexpr const char* ExtendedFontsFolder = "extendedFontsFolder";
		};

		// one path of a game: { "name": ..., "value": ..., "enabled": ... }; enabled is whether the game uses the
		// folder (the enhanced graphics of graphics.gameDetail; the other folders are always used)
		struct Path
		{
			std::string m_Name;
			std::string m_Value;
			bool m_Enabled = true;
		};

		// the paths of one game: { "game": ..., "path": [ ... ] }
		struct GamePaths
		{
			std::string m_Game;
			std::vector<Path> m_Path;
		};

		// a "paths" section: one entry per game
		struct Paths
		{
			std::vector<GamePaths> m_Entries;

			// the value of the path of the game, empty if there is none
			std::string Get(const std::string& game, const std::string& name) const;
			// sets the value (adds the game and the path, enabled, when they are not there yet)
			void Set(const std::string& game, const std::string& name, const std::string& value);
			bool Has(const std::string& game, const std::string& name) const;
			// whether the game uses the path; false if there is none
			bool IsEnabled(const std::string& game, const std::string& name) const;
			// (adds the game and the path, with no value, when they are not there yet)
			void SetEnabled(const std::string& game, const std::string& name, bool enabled);

		private:
			Path* Find(const std::string& game, const std::string& name);
			const Path* Find(const std::string& game, const std::string& name) const;
			Path& FindOrAdd(const std::string& game, const std::string& name);
		};

		struct Multiplayer
		{
			int m_ServerPort = 3030;
			int m_ClientPort = 3030;
			int m_ClientServerPort = 3030;
			std::string m_ClientServerIp = "127.0.0.1";
			std::string m_RecordPlayFile = "";
			bool m_Debug = false;
		};

		struct Sound
		{
			bool m_HqSound = true;
			bool m_FixSpeedSound = true;
			bool m_AutoShowObjectivesForForeignLanguages = false;
			int m_MaxSimultaniousSounds = 10;
			std::string m_MusicType = "ogg";
			bool m_UseMagicCarpet1Music = false;
			bool m_Awe32GmIntroMusic = true;
			int m_Awe32BufferMs = 200;
			int m_DlcSpeechVolume = 180;
			bool m_OggMusicAlternative = false;
			Paths m_Paths; // speechFolder, oggFolder, awe32RomFolder
		};

		struct GameDetail
		{
			int m_GameResWidth = 640;
			int m_GameResHeight = 480;
			int m_GameUiScale = 1;
			int m_MapEntityScale = 1;
			bool m_Sky = true;
			bool m_Reflections = true;
			bool m_DynamicLighting = true;
			int m_ViewDistanceScale = 2;
			float m_FogScale = 1.0f;
			// frames per second drawn between the game ticks (interpolation): -1 = off, 0 = the display refresh rate
			int m_InterpolationFps = -1;
			// the graphics folders: highResGraphicsFolder, fixedMenuGraphicsFolder, fixedTmapsFolder, extendedFontsFolder;
			// enabled = the game uses them
			Paths m_Paths;
		};

		struct Threading
		{
			bool m_IsActive = false;
			float m_SizePercentToThreadRender = 10.0f;
			float m_SizePercentToThreadRenderSprites = 0.5f;
			int m_NumberOfRenderThreads = 0;
			bool m_AssignToSpecificCores = false;
		};

		// Looking Glass (lenticular) output: a quilt of rows x columns cells, each the whole frame at the cell size
		struct LookingGlass
		{
			bool m_Enabled = false;
			int m_Rows = 6;
			int m_Columns = 8;
			int m_CellWidth = 420;    // the game resolution (menus, UI and each view); the window is the whole quilt
			int m_CellHeight = 560;
			int m_ViewSpacing = 8;    // camera step between neighbouring views, in world units (a tile is 256)
			int m_Convergence = 2048;   // distance at the display surface (zero parallax), in world units; 0 = parallel views
			bool m_Display = false;     // the hologram on the Looking Glass (calibration from Bridge); false = the quilt in a window
			std::string m_BridgePath;   // Looking Glass Bridge's folder; empty = the newest in the default install location
		};

		// Anaglyph stereo (F11 in game): the glasses' lens colours, "#RRGGBB"
		struct Anaglyph
		{
			std::string m_LeftColour = "#FF0000";
			std::string m_RightColour = "#00A8A8";
			float m_GhostReduction = 0.1f;   // how much of the other eye each lens lets through, cancelled out (0 - 0.5; 0 = off)
		};

		// VR headset output through OpenXR: the head steers the camera, the eyes go to the headset
		struct OpenXR
		{
			bool m_Enabled = false;
			int m_EyeWidth = 1680;    // the game resolution (menus, UI and each eye) while a headset is found: a Meta Quest 3
			int m_EyeHeight = 1760;   // eye; 0 = the headset eye's shape at the in-game resolution's height
			int m_EyeSeparation = 10;        // the cameras apart, in map units (256 a tile); the original VR mode had 40, which makes the world look a miniature
			float m_EyeCentreOffset = 0.0f;  // added to each eye's straight ahead (from the runtime's field of view), a fraction of the eye's width, + towards the nose
			bool m_SwapEyes = false;         // the left eye's image to the right eye and back
			float m_HudDistance = 2.0f;      // the HUD's panel in front of the head, in metres
			float m_HudAngle = 40.0f;        // how wide the HUD's panel looks, in degrees
			float m_CarpetHeight = 0.8f;     // the carpet under the player, in metres below the eyes (0: none)
		};

		struct Hardware
		{
			bool m_BilinearFiltering = false;
			int m_AntiAliasing = 0;   // MSAA samples: 0 = off, 2, 4 or 8 (capped to what the GPU supports)
			LookingGlass m_LookingGlass;
			Anaglyph m_Anaglyph;
			OpenXR m_OpenXR;
		};

		// Position of one element of the in-game UI on the screen (not used at the 320x200 / 640x480 default resolutions)
		struct UiElement
		{
			std::string m_Alignment = "left";   // "left", "center" or "right"
			int m_MarginX = 0;   // from the aligned edge (left/right), or from the middle (center, + = right)
			int m_MarginY = 0;   // down from the top (top bar, spell icons) or up from the bottom (spell menu)
		};

		struct InGameUi
		{
			UiElement m_TopBar = { "left" };      // the mini-map and the health/mana bars
			UiElement m_SpellIcons = { "right" }; // the selected left/right spell icons
			UiElement m_SpellMenu = { "center" }; // the spell selection menu at the bottom
		};

		struct Graphics
		{
			int m_DisplayIndex = 0;
			int m_WindowResWidth = 640;
			int m_WindowResHeight = 480;
			bool m_MaintainAspectRatio = true;
			bool m_StartWindowed = false;
			std::string m_Render = "HW";
			GameDetail m_GameDetail;
			Threading m_Threading;
			Hardware m_Hardware;
			InGameUi m_InGameUi;
		};

		struct Game
		{
			std::string m_Language; // all the games: a code of GameLanguages, AskGameLanguage or empty
			int m_MaxGameFps = 20; // all the games, 0 unlocked
			int m_MenuFps = 30; // the menus of both games, 0 unlocked
			bool m_SkipIntro = false;
			int m_Mc1EntityLimit = 32767; // MC1 / HW: 1000 the original, up to 32767
			bool m_Mc1SpellMenu = true;   // MC1 / HW: Ctrl in flight shows a spell menu (as MC2)
			bool m_Mc1FollowFix = true; // MC1 / HW: the fixed creature chain (dragon segments, a dead leader)
			bool m_Mc1Enhanced = true; // MC1 / HW: mc1Mode enhanced (true) or classic (false, the limits of the original)
			bool m_Mc1FarActive = true; // MC1 / HW: mc1FarActive
			bool m_Mc1FarReflections = true; // MC1 / HW: mc1FarReflections
			bool m_Mc1MapEdgeFlags = false; // MC1 / HW: mc1MapEdgeFlags
			bool m_Mc1MapDiscs = true; // MC1 / HW: mc1MapDiscs
			bool m_Mc2MapEdgeFlags = false; // MC2 and its DLC: mc2MapEdgeFlags
			bool m_Mc2MapDiscs = false; // MC2 and its DLC: mc2MapDiscs
			bool m_Mc2LargeMapScreen = false; // MC2 and its DLC: mc2LargeMapScreen
			bool m_Mc1ContinuousManaBars = true; // MC1 / HW: mc1ContinuousManaBars
		};

		struct Mouse
		{
			std::string m_Name = "";
			bool m_InvertYAxis = true;
			bool m_InvertXAxis = false;
			float m_MouseScaleX = 1.0f;
			float m_MouseScaleY = 1.0f;
			bool m_DisableLRButtonsMenuOpen = false;
			uint16_t m_SpellLeft = 1;
			uint16_t m_SpellRight = 2;
			uint16_t m_Map = 0;
			uint16_t m_SpellMenu = 0;
			uint16_t m_SpellMenuMark = 0;
		};

		struct Keyboard
		{
			std::string m_Name = "";
			uint16_t m_Forward = 0;
			uint16_t m_Backwards = 0;
			uint16_t m_Left = 0;
			uint16_t m_Right = 0;
			uint16_t m_Map = 0;
			uint16_t m_SpellMenu = 0;
			uint16_t m_SpellMenuMark = 0;
			bool m_DisableLRKeyRoll = false;
		};

		struct GamePad
		{
			std::string m_Name = "";
			uint16_t m_ControllerId = 0;
			uint16_t m_ButtonMiniMap = 0;
			uint16_t m_ButtonSpell = 0;
			uint16_t m_ButtonPauseMenu = 0;
			uint16_t m_ButtonEsc = 0;
			uint16_t m_ButtonFireL = 0;
			uint16_t m_ButtonFireR = 0;
			uint16_t m_ButtonFwd = 0;
			uint16_t m_ButtonBack = 0;
			uint16_t m_ButtonMenuSelect = 0;
			uint16_t m_TriggerDeadZone = 3000;
			bool m_HapticEnabled = false;
			uint16_t m_HapticMaxGain = 75;
			uint16_t m_HatNav = 0;
			uint16_t m_HatMov = 0;
			bool m_HatNavInv = false;
			bool m_HatMovInv = false;
			uint16_t m_AxisLong = 0;
			uint16_t m_AxisLongDeadZone = 3000;
			uint16_t m_AxisLongNavDeadZone = 6000;
			bool m_AxisLongInv = false;
			uint16_t m_AxisTrans = 0;
			bool m_AxisTransInv = false;
			uint16_t m_AxisTransDeadZone = 3000;
			uint16_t m_AxisTransNavDeadZone = 6000;
			uint16_t m_AxisNavNs = 0;
			bool m_AxisNavNsInv = false;
			uint16_t m_AxisNavEw = 0;
			bool m_AxisNavEwInv = false;
			uint16_t m_AxisFireR = 0;
			uint16_t m_AxisFireL = 0;
			uint16_t m_AxisYaw = 0;
			bool m_AxisYawInv = false;
			uint16_t m_AxisYawDeadZone = 3000;
			std::vector<Maths::Zone> m_AxisYawSensitivity;
			uint16_t m_AxisPitch = 0;
			bool m_AxisPitchInv = false;
			uint16_t m_AxisPitchDeadZone = 3000;
			std::vector<Maths::Zone> m_AxisPitchSensitivity;
		};

		struct Controls
		{
			Mouse m_Mouse;
			Keyboard m_Keyboard;
			GamePad m_GamePad;
		};

		std::string m_Name;
		std::string m_Version;
		std::string m_LaunchArguments;
		Paths m_Paths; // gameFolder, cdFolder
		Multiplayer m_Multiplayer;
		Sound m_Sound;
		Graphics m_Graphics;
		Game m_Game;
		Controls m_Controls;
	};

	static std::string DefaultSoundPath(const std::string& game, const std::string& key);
	static void SetDefaultSoundPaths(Settings::Paths& paths);

	Config(std::string fileName);
	bool LoadFromFile();
	bool LoadFromFile(std::string fileName);
	bool SaveToFile();
	bool SaveToFile(std::string fileName);

    Settings GetSettingsFromDoc();
	Settings GetSettings(json& document);
	Settings::Graphics GetGraphics(const json& settings);
	Settings::GameDetail GetGameDetail(const json& graphics);
	Settings::Threading GetThreading(const json& graphics);
	Settings::Hardware GetHardware(const json& graphics);
	Settings::InGameUi GetInGameUi(const json& graphics);
	Settings::UiElement GetUiElement(const json& inGameUi, const char* name, const Settings::UiElement& defaults);
	Settings::Sound GetSound(const json& settings);
	Settings::Paths GetPaths(const json& parent);
	Settings::Paths GetSettingsPaths(const json& settings);
	void ReadOldFolders(const json& settings, Settings& values);
	Settings::Controls GetControls(const json& settings);
	Settings::Multiplayer GetMultiplayer(const json& settings);
	Settings::Game GetGame(const json& settings);

	void SaveLaunchArgumentsToDoc(Config::Settings settings);
	void SaveSoundToDoc(Settings::Sound soundSettings);
	void SavePathsToDoc(const Settings::Paths& paths); // the "paths" of the settings entry
	void SetPaths(json& parent, const Settings::Paths& paths);
	void SaveMultiplayerToDoc(Settings::Multiplayer multiplayerSettings);
	void SaveGraphicsToDoc(Settings::Graphics graphics);
	void SaveGameDetailToDoc(Settings::GameDetail gameDetail);
	void SaveThreadingToDoc(Settings::Threading threading);
	void SaveHardwareToDoc(Settings::Hardware hardware);
	void SaveInGameUiToDoc(Settings::InGameUi inGameUi);
	void SaveGameToDoc(Settings::Game gameSettings);
	void SaveControlsToDoc(Settings::Controls controlSettings);
};

#endif //CONFIG_H