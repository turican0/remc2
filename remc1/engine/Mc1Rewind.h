#pragma once

#include <cstdint>

#include "Mc1GameState.h"

// port: Save Level / Load Level of the pause menu. The state at the first frame of the level is kept in memory and
// the input of player 0 of each frame since then (with the speed and the keys out of the input); Save writes them
// (c:/carpet.cd/save/lev%05d.dat), Load goes back to the start and replays them fast, the recording (REMC1_RECORD)
// cut to the start, so it stays one recording without the frames after the save

constexpr uint8_t mc1RewindKill = 1; // Shift+K: the wizard dies
constexpr uint8_t mc1RewindFail = 2; // Shift+F: the level failed (cheat)
constexpr uint8_t mc1RewindWin = 4; // Shift+C: the level completed (cheat)

void Mc1RewindLevelLoaded(); // after LoadLevel_407A0_40AE0, the start taken at the next frame
void Mc1RewindFrameStart(); // the start of a frame of the game (GameFrame_34530_348F0)
void Mc1RewindLocalAction(uint8_t action); // a key out of the input in this frame
bool Mc1RewindInput(Type_Mc1PlayerInput* input); // PlayerEvents: the saved frame while replaying
void Mc1RewindRecord(const Type_Mc1PlayerInput* input); // PlayerEvents: the frame to the history
bool Mc1RewindReplaying();
bool Mc1RewindTakeFinished(); // the replay of Load ended (once)
int32_t Mc1RewindProgress(); // 0-100 of the replay
bool Mc1RewindShowFrame(); // while replaying: a frame drawn now and then
bool Mc1RewindCanSave();
bool Mc1RewindCanLoad();
bool Mc1RewindSave();
bool Mc1RewindLoad();
