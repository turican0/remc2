#pragma once
#ifndef DLC_GAME_H
#define DLC_GAME_H

// The played DLC and its connection with the engine. Without --dlc nothing of it changes the game.

#include <string>
#include <vector>

#include "../engine/BasicTerrain.h"
#include "../engine/Basic.h"
#include "../engine/Type_SpriteDef_D951C.h"

int DlcTool(); // --check-dlc, --pack-dlc, --unpack-dlc: exit code of the program, -1 when none was asked for
bool DlcStart(); // --dlc; false: the DLC has errors, they were shown
constexpr int DlcLevelsOnMap = 64;
bool DlcActive();
void DlcShapeLand(uint8_t* height); // the generator has the heights and nothing else yet
void DlcShapeCave(uint8_t* height, uint8_t* ceiling, uint8_t* angle); // it made the ceiling
void DlcLevelStart(); // the land of the level was generated
void DlcTick(); // after the things of the game
void DlcNewEntity(size_t index);
bool DlcStaysOut(type_entity_0x6E8E* entity); // people of the script do not vanish in the houses
bool DlcSleeps(type_entity_0x6E8E* creature); // stands still until something hits it
bool DlcHeldWizard(type_entity_0x6E8E* wizard); // the script took his control away
std::string DlcScreenText(bool objective); // the objective or the spoken line, in the letters of the game, may be empty
void DlcObjectiveTargets(std::vector<axis_3d>& places, bool& ground); // for the map; ground: a place, not things
void DlcSaveLevel(int file); // beside the save of the game
bool DlcLoadLevel(int file);
bool DlcCanLoadLevel(int file); // the save is of this version of the level
std::vector<uint8_t> DlcSaveState(); // the same for a recording
bool DlcLoadState(const std::vector<uint8_t>& data);
bool DlcNextLevel(); // the movies and the map before a level, false: Escape on the map
bool DlcLevelOver(bool won); // false: there is nothing more to play
int DlcLevelNumber(); // of the played level, its order in the campaign
void DlcFillLevel(Type_Level_2FECE* level);
std::vector<uint8_t> DlcMenuMusic(); // the file, empty: the one of the original game
constexpr int16_t DlcFirstSprite = 1000; // the numbers of the own sprites, only for the renderers
int16_t DlcSprite(const type_entity_0x6E8E* entity); // 0: draw the one of the game
Type_SpriteDef_D951C* DlcSpriteDef(int16_t sprite);
Type_Sprite** DlcTmap(int tmap);
int DlcSpellCost(int spell); // the price given by the script, needs no castle; -1: as in the game
const bitmap_pos_struct_t& DlcSpellIcon(const bitmap_pos_struct_t& icon, int spell, int level, bool big); // the one of the level or the same
void DlcLevelPictures(bitmap_pos_struct_t* icons); // loads those of the level, the icons over the ones of the game
void DlcMenuIntro(); // the movie and the title of the DLC, when the main menu waits too long
void DlcMenuPicture(uint8_t* picture); // the name of the DLC into the one of the main menu
void DlcToMenu(); // the main menu, its new game leads back to the DLC
void DlcSaveProgress(int slot); // in the main menu
void DlcLoadProgress(int slot);
void DlcNetworkGame(bool played); // the DLC does not touch it
std::string DlcSaveDirectory(const std::string& saveDirectory); // the saves of the original campaign stay untouched

#endif //DLC_GAME_H
