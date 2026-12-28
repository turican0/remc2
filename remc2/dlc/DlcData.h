#pragma once
#ifndef DLC_DATA_H
#define DLC_DATA_H

// Contents of a DLC, read and checked (docs/dlc-format.md, chapters 2 to 4). Knows nothing of the engine.

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "DlcPackage.h"
#include "McsScript.h"

struct DlcPoint { int x = 0, y = 0; }; // tiles

struct DlcRegion
{
	enum class Shape : uint8_t { Circle, Rect, Polygon } shape = Shape::Circle;
	std::vector<DlcPoint> points; // center; two corners; corners
	int radius = 0;
	DlcPoint Middle() const;
};

struct DlcWall
{
	std::vector<std::vector<DlcPoint>> lines;
	int height = 48;
};

struct DlcGroupItem
{
	std::string type; // mc2:goat, zanzanar:stone_frog
	std::vector<DlcPoint> at;
	std::string region; // or here, count times
	int count = 1;
	std::string name;
	int yaw = 0;
	bool hasTarget = false; // of a portal
	DlcPoint target;
	int mana = 20000; // thrown out by a volcano
	int height = 0; // of a fire or smoke above the ground, 256 is a tile
};

// Land under the sea with its walls.
struct DlcSunk
{
	std::vector<std::string> except; // regions that stay above
	bool hasAround = false;
	DlcPoint around; // comes to the place given to terrain.raise
};

// Land added to the generated heights before the game makes shores and surfaces of them.
struct DlcAddedLand { std::string region; int height = 0, shore = 0; };

// Parameters of the original generator; the names of the fields are from Type_Level_2FECE.
struct DlcGenerator
{
	int seed = 0, offset = 0, raise = 0, gnarl = 0;
	int river = 2, lriver = 81, source = 192, snLin = 22, snFlt = 0, bhLin = 1, bhFlt = 14, rkSte = 0;
};

// A wizard led by the computer.
struct DlcWizard
{
	uint32_t spells = 0xffffffff; // bits, in the order of DlcSpells
	int aggression = 128, perception = 128, reflexes = 128; // 0 to 255
	int life = 100; // percent
	int spellLevel = 1; // 1 to 3
};

constexpr int DlcWizardCount = 8;
extern const char* const DlcWizardNames[DlcWizardCount]; // the first one is the player
extern const std::vector<std::string> DlcSpells; // mc2:fireball, in the order of the game

constexpr int DlcMapWidth = 1280, DlcMapHeight = 960; // the picture of the campaign
constexpr int DlcLogoWidth = 320, DlcLogoHeight = 26; // at most
constexpr int DlcFrameWidth = 640, DlcFrameHeight = 480;

struct DlcLevel
{
	std::string name, title, next;
	std::string description; // on the map, may be empty
	bool hasPlace = false;
	DlcPoint place; // on the map of the campaign, pixels
	std::string mapType; // day, night, cave
	int caveHeight = 0;
	DlcGenerator generator;
	DlcPoint start;
	bool allSpells = false;
	int spellLevel = 1; // of the player, 1 to 3
	DlcWizard wizards[DlcWizardCount];
	std::vector<DlcAddedLand> land;
	std::map<std::string, DlcSunk> sunk; // at most one
	std::map<std::string, DlcPoint> markers;
	std::map<std::string, DlcRegion> regions;
	std::map<std::string, DlcWall> walls;
	std::map<std::string, std::vector<DlcGroupItem>> groups;
	std::shared_ptr<const Mcs::Program> script;
};

struct DlcDialog { std::string speaker, portrait; int ticks = 0; };

struct DlcData
{
	DlcPackage package;
	std::string id, version, title, defaultLanguage;
	std::string saveFolder; // in SAVE/DLC
	std::string logo; // its name for the intro, may be empty
	std::string menuMusic; // of the main menu and the map, may be empty
	std::vector<std::string> authors;
	std::string mapPicture; // of the campaign, may be empty
	std::string mapFrame; // over it, may be empty
	std::map<std::string, std::string> movies; // intro, before:<level> or after:<level>, mc2:cut6
	std::vector<DlcLevel> levels;
	int startLevel = 0;
	std::map<std::string, DlcDialog> dialogs;
	std::map<std::string, std::map<std::string, std::string>> texts; // language, name

	// false and all the errors found; the warnings say what this version of the game does not do yet
	bool Load(const std::string& path, std::vector<std::string>& errors, std::vector<std::string>& warnings);
	int FindLevel(const std::string& name) const; // -1: not there
	std::string Text(const std::string& name, const std::string& language) const;
};

#endif //DLC_DATA_H
