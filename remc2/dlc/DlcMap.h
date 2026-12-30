#pragma once
#ifndef DLC_MAP_H
#define DLC_MAP_H

// The map screen 258350 of the original campaign with the picture, places and texts of a DLC.

#include <array>
#include <map>
#include <set>
#include <string>

#include "DlcData.h"
#include "../engine/Basic.h"

struct DlcProgress
{
	std::set<std::string> done;
	int open = -1; // comes next, -1: the campaign is finished
	std::map<std::string, int> values; // campaign.set
	std::map<std::string, std::array<uint32_t, 5>> scores; // of the done levels, as 17DBC8

	void Save(const DlcData& dlc, const std::string& file) const;
	bool Load(const DlcData& dlc, const std::string& file); // false: not there or damaged, nothing changes
};

void DlcMovie(const DlcData& dlc, const std::string& name); // mc2:intro, mc2:cut1 to mc2:cut6 or an own one
void DlcIntro(const DlcData& dlc, const std::string& movie); // the logo, the movie (may be empty) and the title
void DlcSetIntro(const DlcData& dlc, const std::string& movie); // for the main menu, which plays them when nobody does anything

// the places of 257160 that differ for an own movie
FILE* DlcMoviePicture(); // nullptr: another movie plays
FILE* DlcMovieSound(); // the banks in place of SOUND.DAT
bool DlcMovieMusic(); // false: play the one of the game
void DlcMovieSpeech(int index); // a sample the music is quieter under
void DlcMovieFrame(); // before each picture
char* DlcMovieText(int index); // nullptr: another movie plays

// the places of the original intro that differ
void DlcIntroMovie();
void DlcMenuName(const DlcData& dlc, uint8_t* picture);
void DlcLogoName(uint8_t* picture, const TColor* palette); // under the logo 264850
void DlcTitleOpen(bool open);
void DlcTitleName(uint8_t* picture, const TColor* palette, int frame, bool draw); // under the title of INTRO2.DAT, false: takes it away before the next frame
int DlcShowMap(const DlcData& dlc, DlcProgress& progress, int last, bool won); // last: played level or -1; the chosen one, -1: left

// the places of the original screen that differ
bool DlcMapOpen();
void DlcMapPicture(); // over the original one
bool DlcMapFrame(); // in place of 266CC3, false: the DLC has none
void DlcMapNew(); // its buttons
void DlcMapSaved(int slot);
void DlcMapLoaded(int slot);
std::string DlcMapSlot(int slot); // file
std::string DlcMapSlotProgress(int slot); // the one beside it
std::string DlcMapTitle(int portal);
std::string DlcMapDescription(int portal);
void DlcMapSpeak(int portal);
void DlcMapSpoken(bool stop); // the music comes back after the description

// a PNG in the size of the original picture and in the colours of the level, 0 is transparent; false: it could not be read
bool DlcScaledPicture(const DlcData& dlc, const std::string& name, const TColor* palette, int width, int height, uint8_t* to);

#endif //DLC_MAP_H
