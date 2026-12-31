#include "DlcGame.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>

#ifdef _MSC_VER
#include <windows.h>
#endif

#include <nlohmann/json.hpp>

#include "DlcData.h"
#include "DlcMap.h"
#include "DlcPlay.h"
#include "../engine/CommandLineParser.h"
#include "../engine/GameBitmapIndexes.h"
#include "../engine/Level.h"
#include "../portability/port_sdl_vga_mouse.h"
#include "../shared/EventDispatcher.h"
#include "../shared/ResourceType.h"
#include "../engine/MenusAndIntros.h"
#include "../engine/engine_support.h"
#include "../engine/read_config.h"
#include "../utilities/DataFileIO.h"

static std::unique_ptr<DlcData> playedDlc;
static int playedLevel = 0;
static std::unique_ptr<DlcPlay> play;
static DlcProgress progress;
static int lastLevel = -1; // played, for the map
static bool lastWon = false;
static std::set<std::string> shownMovies; // not again after a defeat
static bool progressRead = false;
static bool networkGame = false;
static bool menuShown = false; // the main menu comes first, as in the original game
static bool chosenLevel = false; // --dlc-level: straight into it

// ---- tools ----

// The game is a window program, the lines go to the console it was started from.
static void OpenConsole()
{
#ifdef _MSC_VER
	if (_fileno(stdout) < 0 && AttachConsole(ATTACH_PARENT_PROCESS))
	{
		FILE* file;
		freopen_s(&file, "CONOUT$", "w", stdout);
	}
	SetConsoleOutputCP(CP_UTF8);
#endif
}

static bool CheckDlc(const std::string& path)
{
	DlcData dlc;
	std::vector<std::string> errors, warnings;
	const bool good = dlc.Load(path, errors, warnings);
	for (const std::string& error : errors)
		printf("error: %s\n", error.c_str());
	for (const std::string& warning : warnings)
		printf("warning: %s\n", warning.c_str());
	if (good)
		printf("%s %s: %d levels, no errors\n", dlc.id.c_str(), dlc.version.c_str(), (int)dlc.levels.size());
	return good;
}

int DlcTool()
{
	const std::string& name = CommandLineParams.GetDlcTool();
	if (name.empty())
		return -1;
	OpenConsole();
	std::string path = CommandLineParams.GetDlcPath(), error;
	while (path.size() > 1 && (path.back() == '/' || path.back() == '\\'))
		path.pop_back();
	bool good = false;
	if (name == "--check-dlc")
		good = CheckDlc(path);
	else if (name == "--pack-dlc")
	{
		const std::string file = path + ".binz";
		good = CheckDlc(path) && DlcPackage::Pack(path, file, error);
		if (good)
			printf("%s was made\n", file.c_str());
	}
	else if (path.size() > 5 && path.compare(path.size() - 5, 5, ".binz") == 0)
	{
		const std::string folder = path.substr(0, path.size() - 5);
		good = DlcPackage::Unpack(path, folder, error);
		if (good)
			printf("%s was made\n", folder.c_str());
	}
	else
		error = path + " is not a .binz file";
	if (!error.empty())
		printf("error: %s\n", error.c_str());
	fflush(stdout);
	return good ? 0 : 1;
}

// ---- campaign ----

static std::string ProgressFile() { return SaveDirectory() + "/campaign.json"; }

// ---- game ----

bool DlcStart()
{
	const std::string path = CommandLineParams.GetDlcPath();
	if (path.empty())
		return true;
	auto dlc = std::make_unique<DlcData>();
	std::vector<std::string> errors, warnings;
	if (dlc->Load(path, errors, warnings))
	{
		const std::string& name = CommandLineParams.GetDlcLevel();
		playedLevel = name.empty() ? dlc->startLevel : dlc->FindLevel(name);
		if (playedLevel < 0)
			errors.push_back("--dlc-level: there is no level " + name);
	}
	for (const std::string& warning : warnings)
		Logger->warn("DLC: {}", warning);
	if (!errors.empty())
	{
		std::string text;
		for (size_t i = 0; i < errors.size(); i++)
		{
			Logger->error("DLC: {}", errors[i]);
			if (i < 15)
				text += errors[i] + "\n";
			else if (i == 15)
				text += "...";
		}
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "DLC", text.c_str(), nullptr);
		return false;
	}
	Logger->info("DLC {} {}, level {}", dlc->id, dlc->version, dlc->levels[playedLevel].name);
	playedDlc = std::move(dlc);
	chosenLevel = !CommandLineParams.GetDlcLevel().empty();
	progress.open = playedLevel;
	progressRead = false;
	menuShown = false;
	return true;
}

static void PlayMovieOf(const std::string& when, int level)
{
	if (level < 0)
		return;
	const auto movie = playedDlc->movies.find(when + playedDlc->levels[level].name);
	if (movie != playedDlc->movies.end() && shownMovies.insert(movie->first).second)
		DlcMovie(*playedDlc, movie->second);
}

static std::string IntroMovie()
{
	const auto movie = playedDlc->movies.find("intro");
	return movie == playedDlc->movies.end() ? std::string() : movie->second;
}

void DlcMenuIntro() { DlcSetIntro(*playedDlc, IntroMovie()); }

bool DlcNextLevel()
{
	if (chosenLevel)
	{
		chosenLevel = false;
		return true;
	}
	if (!progressRead && !playedDlc->mapPicture.empty() && CommandLineParams.GetDlcLevel().empty())
		progress.Load(*playedDlc, ProgressFile()); // the save folder was not known in DlcStart
	progressRead = true;
	if (!config_skip_screen && CommandLineParams.GetDlcLevel().empty())
		if (shownMovies.insert("intro").second) // in place of the one of the original game
			DlcIntro(*playedDlc, IntroMovie());
	if (!menuShown && CommandLineParams.GetDlcLevel().empty())
	{
		menuShown = true;
		return false;
	}
	PlayMovieOf("before:", progress.open);
	if (playedDlc->mapPicture.empty())
		return true;
	const int level = DlcShowMap(*playedDlc, progress, lastLevel, lastWon);
	lastWon = false; // the scores were shown
	if (level < 0)
		return false;
	playedLevel = level;
	return true;
}

bool DlcLevelOver(bool won)
{
	const DlcLevel& level = playedDlc->levels[playedLevel];
	const bool map = !playedDlc->mapPicture.empty();
	if (won)
	{
		const std::string next = play && !play->Next().empty() ? play->Next() : level.next;
		progress.done.insert(level.name);
		uint32_t* scores = levelScores_17DBC8 + 5 * std::min<int>(gameState_D41A4.levelnumber_43w, DlcLevelsOnMap); // 263AB0
		std::copy(scores, scores + 5, progress.scores[level.name].begin());
		PlayMovieOf("after:", playedLevel);
		if (playedLevel == progress.open) // not a finished one once more
			progress.open = playedDlc->FindLevel(next);
		if (map && CommandLineParams.GetDlcLevel().empty())
			progress.Save(*playedDlc, ProgressFile());
	}
	play.reset();
	lastLevel = playedLevel;
	lastWon = won;
	if (won)
		playedLevel = progress.open;
	return map || (won && playedLevel >= 0);
}

bool DlcActive() { return playedDlc && !networkGame; }
int DlcLevelNumber() { return playedLevel; }
std::vector<uint8_t> DlcMenuMusic()
{
	std::vector<uint8_t> file;
	if (DlcActive() && !playedDlc->menuMusic.empty())
		playedDlc->package.Read(playedDlc->menuMusic, file);
	return file;
}

static const TColor* LevelPalette(const DlcLevel& level)
{
	static uint8_t colors[4096];
	const std::string path = cdDataPath + "/DATA/" + (level.mapType == "cave" ? "PALC-0.DAT" : level.mapType == "night" ? "PALN-0.DAT" : "PALD-0.DAT");
	uint8_t* data = colors;
	DataFileIO::ReadFileAndDecompress(path.c_str(), &data);
	return (const TColor*)colors;
}

// The pictures of the things, tmaps from DlcFirstTmap on.
struct OwnSprite { std::vector<uint8_t> data; Type_Sprite* sprite = nullptr; Type_SpriteDef_D951C def{}; };
static std::vector<OwnSprite> ownSprites;
static size_t mineSprites = 0; // then those of the own things
constexpr int mineSprite = 66;

static void LoadThings(const DlcLevel& level, const TColor* palette)
{
	const auto mine = level.pictures.find("mc2:mine");
	const std::vector<std::string> mines = mine == level.pictures.end() ? std::vector<std::string>() : mine->second;
	const int scale = bigSprites ? 4 : 1;
	mineSprites = mines.size();
	ownSprites.resize(mineSprites + level.things.size());
	for (size_t i = 0; i < ownSprites.size(); i++)
	{
		OwnSprite& own = ownSprites[i];
		const DlcThing* thing = i < mineSprites ? nullptr : &level.things[i - mineSprites];
		const int width = thing ? thing->pictureWidth : 58 * scale, height = thing ? thing->pictureHeight : 51 * scale;
		own.data.assign(sizeof(Type_Sprite) + (size_t)width * height + 2, 0);
		own.sprite = (Type_Sprite*)own.data.data();
		own.sprite->flags_0 = 2; // as the original one
		own.sprite->width = (uint16_t)width;
		own.sprite->height = (uint16_t)height;
		DlcScaledPicture(*playedDlc, thing ? thing->picture : mines[i], palette, width, height, (uint8_t*)own.sprite->textureBuffer);
		own.def = spriteDefsTable_D951C[mineSprite];
		if (thing)
			own.def.worldSize_8 = (uint16_t)thing->height;
		own.def.textureIdx_0 = (uint16_t)(DlcFirstTmap + i);
	}
}

int16_t DlcSprite(const type_entity_0x6E8E* entity)
{
	if (ownSprites.empty() || !DlcActive())
		return 0;
	if (entity->class_0x3F_63 == 2 && entity->model_0x40_64 == 3)
	{
		const int thing = play ? play->OwnThing(entity) : -1;
		return thing < 0 || mineSprites + thing >= ownSprites.size() ? 0 : (int16_t)(DlcFirstSprite + mineSprites + thing);
	}
	if (!mineSprites || entity->spriteIndex_0x5A_90 != mineSprite)
		return 0;
	if (entity->class_0x3F_63 == 9 && entity->model_0x40_64 == 29) // thrown
		return DlcFirstSprite;
	if (entity->class_0x3F_63 != 10 || entity->model_0x40_64 != 78)
		return 0;
	return (int16_t)(DlcFirstSprite + (play ? std::min<int>(play->Picture(entity), (int)mineSprites - 1) : 0));
}

Type_SpriteDef_D951C* DlcSpriteDef(int16_t sprite) { return &ownSprites.at(sprite - DlcFirstSprite).def; }

Type_Sprite** DlcTmap(int tmap)
{
	const size_t index = (size_t)(tmap - DlcFirstTmap);
	if (index >= ownSprites.size())
		return nullptr;
	Type_Sprite*& sprite = ownSprites[index].sprite;
	if (!m_spriteFrameCount[tmap]) // new or the renderer is
	{
		m_spriteFrameCount[tmap] = 1;
		EventDispatcher::I->DispatchEvent<ResourceType, uint32_t, uint8_t*, uint32_t, uint32_t>(EventType::E_RESOURCE_CHANGE, ResourceType::TEXTURE_LOADED,
			(uint32_t)tmap, (uint8_t*)sprite->textureBuffer, sprite->width, sprite->height);
	}
	return &sprite;
}

// The name of the spell, the original ones come back in a level without it.
static void SpellNames(const DlcLevel* level)
{
	static std::map<int, char*> originals;
	static std::vector<std::string> names;
	for (const auto& one : originals)
		langStrings_E9C4C[one.first] = one.second;
	originals.clear();
	names.clear();
	if (!level)
		return;
	names.reserve(level->spellLooks.size());
	for (const auto& look : level->spellLooks)
	{
		if (look.second.name.empty())
			continue;
		names.push_back(DlcGameLetters(playedDlc->Text(look.second.name, gameLanguage)));
		for (const auto& one : SPELLS_BEGIN_BUFFER_str[look.first].subspell)
			if (originals.emplace(one.hintText_0x16x, langStrings_E9C4C[one.hintText_0x16x]).second)
				langStrings_E9C4C[one.hintText_0x16x] = &names.back()[0];
	}
}

int DlcSpellCost(int spell) { return DlcActive() && play ? play->SpellCost(spell) : -1; }

static std::map<int, bitmap_pos_struct_t> levelIcons; // 6 * spell + 2 * level + big

const bitmap_pos_struct_t& DlcSpellIcon(const bitmap_pos_struct_t& icon, int spell, int level, bool big)
{
	const auto own = levelIcons.empty() || !DlcActive() || level < 0 || level > 2 ? levelIcons.end() : levelIcons.find(6 * spell + 2 * level + big);
	return own == levelIcons.end() ? icon : own->second;
}

void DlcLevelPictures(bitmap_pos_struct_t* icons)
{
	static std::vector<std::vector<uint8_t>> pictures;
	const DlcLevel* level = DlcActive() && playedLevel >= 0 ? &playedDlc->levels[playedLevel] : nullptr;
	SpellNames(level);
	pictures.clear();
	levelIcons.clear();
	ownSprites.clear();
	std::fill(m_spriteFrameCount.begin() + DlcFirstTmap, m_spriteFrameCount.end(), (uint16_t)0);
	if (!level)
		return;
	const TColor* palette = LevelPalette(*level);
	LoadThings(*level, palette);
	const auto draw = [&](int index, const std::string& name)
	{
		const int width = icons[index].width_4, height = icons[index].height_5;
		std::vector<uint8_t> pixels((size_t)width * height), packed;
		if (!DlcScaledPicture(*playedDlc, name, palette, width, height, pixels.data()))
			return false;
		EncodeRLE(pixels.data(), pixels.data(), width, height, packed);
		pictures.push_back(std::move(packed));
		icons[index].data = pictures.back().data();
		return true;
	};
	for (const auto& look : level->spellLooks)
	{
		for (int level = (int)look.second.icons.size() - 1; level >= 0; level--) // the first one stays in the place of the original
			for (int big = 0; big < 2; big++)
			{
				const int index = (big ? SPELL_FIREBALL_BIG : SPELL_FIREBALL_SMALL) + look.first;
				if (draw(index, look.second.icons[level]) && look.second.icons.size() == 3)
					levelIcons[6 * look.first + 2 * level + big] = icons[index];
			}
		for (int i = 0; i < 3 && i < (int)look.second.levelIcons.size(); i++)
			draw(SPELL_SUB_FIREBALL1_SMALL + 3 * look.first + i, look.second.levelIcons[i]);
	}
}

void DlcMenuPicture(uint8_t* picture)
{
	if (DlcActive())
		DlcMenuName(*playedDlc, picture);
}

// A new game goes on where the last one ended, a finished campaign starts again.
static void OpenWithoutMap()
{
	if (!playedDlc->mapPicture.empty())
		return;
	if (progress.open < 0)
	{
		progress = DlcProgress();
		progress.open = playedDlc->startLevel;
		shownMovies = { "intro" };
	}
	playedLevel = progress.open;
}

void DlcToMenu()
{
	play.reset();
	lastWon = false;
	OpenWithoutMap();
}

void DlcSaveProgress(int slot) { progress.Save(*playedDlc, DlcMapSlotProgress(slot)); }

void DlcLoadProgress(int slot)
{
	progress.Load(*playedDlc, DlcMapSlotProgress(slot));
	progressRead = true;
	lastLevel = -1;
	OpenWithoutMap();
}

void DlcNetworkGame(bool played) { networkGame = played; }

void DlcShapeLand(uint8_t* height)
{
	DlcAddLand(playedDlc->levels[playedLevel], height);
	DlcDigRooms(playedDlc->levels[playedLevel], height, nullptr, nullptr);
}

void DlcShapeCave(uint8_t* height, uint8_t* ceiling, uint8_t* angle) { DlcDigRooms(playedDlc->levels[playedLevel], height, ceiling, angle); }

void DlcLevelStart()
{
	play = std::make_unique<DlcPlay>(*playedDlc, playedDlc->levels[playedLevel], progress.values);
	play->Start();
}

void DlcTick()
{
	if (play)
		play->Tick();
}

void DlcNewEntity(size_t index)
{
	if (play)
		play->NewEntity(index);
}

bool DlcStaysOut(type_entity_0x6E8E* entity) { return play && play->Spawned(entity); }
bool DlcSleeps(type_entity_0x6E8E* creature) { return play && play->Sleeps(creature); }
bool DlcHeldWizard(type_entity_0x6E8E* wizard) { return play && play->Held(wizard); }

std::string DlcScreenText(bool objective) { return !play ? std::string() : objective ? play->ObjectiveText() : play->Text(); }

void DlcObjectiveTargets(std::vector<axis_3d>& places, bool& ground)
{
	if (play)
		play->Targets(places, ground);
}

static std::string SaveFile(int file)
{
	return SaveDirectory() + "/SDLC" + std::to_string(file + 1) + ".DAT"; // as SLEV_55250
}

void DlcSaveLevel(int file)
{
	if (!play)
		return;
	const std::vector<uint8_t> data = play->Save();
	std::ofstream out(std::filesystem::path(SaveFile(file)), std::ios::binary);
	out.write((const char*)data.data(), (std::streamsize)data.size());
	if (!out)
		Logger->error("DLC: the script could not be saved to {}", SaveFile(file));
}

std::vector<uint8_t> DlcSaveState() { return play ? play->Save() : std::vector<uint8_t>(); }
bool DlcLoadState(const std::vector<uint8_t>& data) { return play && play->Load(data); }

static std::vector<uint8_t> ReadSave(int file)
{
	std::ifstream in(std::filesystem::path(SaveFile(file)), std::ios::binary);
	return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

bool DlcCanLoadLevel(int file) { return play && play->Load(ReadSave(file), true); }

bool DlcLoadLevel(int file)
{
	if (play && play->Load(ReadSave(file)))
		return true;
	Logger->error("DLC: {} is missing or of another version of the DLC", SaveFile(file));
	return false;
}

std::string DlcSaveDirectory(const std::string& saveDirectory)
{
	if (!DlcActive())
		return saveDirectory;
	const std::string directory = saveDirectory + "/DLC/" + playedDlc->saveFolder;
	std::error_code code;
	std::filesystem::create_directories(directory, code);
	return directory;
}

void DlcFillLevel(Type_Level_2FECE* to)
{
	const DlcLevel& from = playedDlc->levels[playedLevel];
	memset((void*)to, 0, sizeof(*to));
	to->word_2FECE = 2; // as in LEVELS.DAT
	to->levelID_2FED0 = (uint16_t)(playedLevel + 1);
	to->MapType = from.mapType == "cave" ? MapType_t::Cave : from.mapType == "night" ? MapType_t::Night : MapType_t::Day;
	to->basicHeight_0x2FED3 = (uint8_t)from.caveHeight;
	to->numberOfPlayers_0x2FED7 = 1;
	const DlcGenerator& generator = from.generator;
	to->seed_0x2FEE5 = (uint16_t)generator.seed;
	to->offset_0x2FEE9 = (uint16_t)generator.offset;
	to->raise_0x2FEED = (uint16_t)generator.raise;
	to->gnarl_0x2FEF1 = (uint16_t)generator.gnarl;
	to->river_0x2FEF5 = (uint32_t)generator.river;
	to->lriver_0x2FEF9 = (uint16_t)generator.lriver;
	to->source_0x2FEFD = (uint16_t)generator.source;
	to->snLin_0x2FF01 = (uint16_t)generator.snLin;
	to->snFlt_0x2FF05 = (uint16_t)generator.snFlt;
	to->bhLin_0x2FF09 = (uint16_t)generator.bhLin;
	to->bhFlt_0x2FF0D = (uint16_t)generator.bhFlt;
	to->rkSte_0x2FF11 = (uint16_t)generator.rkSte;

	type_entity_0x30311& start = to->entity_0x30311[1]; // the first one is not used by the game
	start.type_0x30311 = 3;
	start.subtype_0x30311 = 4;
	start.axis2d_4.x = (uint16_t)from.start.x;
	start.axis2d_4.y = (uint16_t)from.start.y;

	for (int i = 0; i < DlcWizardCount; i++)
	{
		Type_WizardMapSettings_0x360D2& wizard = to->WizardMapSettings_0x360D2[i];
		wizard.Aggression_0x360D5 = (int16_t)from.wizards[i].aggression;
		wizard.Reflexes_0x360D9 = (int16_t)from.wizards[i].reflexes;
		wizard.Perception_0x360DD = (int16_t)from.wizards[i].perception;
		wizard.Life_0x3612F = (int16_t)(from.wizards[i].life * 256 / 100);
		for (size_t spell = 0; spell < DlcSpells.size(); spell++)
		{
			wizard.StartingSpells_0x360E1x[spell] = i ? from.wizards[i].spells >> spell & 1 : from.allSpells;
			wizard.spellLevels_0x360FBx[spell] = (uint8_t)((i ? from.wizards[i].spellLevel : from.spellLevel) - 1);
		}
	}
	for (type_str_0x36442& stage : to->stages_0x36442)
		stage.index_0 = -1; // the objectives belong to the script
}
