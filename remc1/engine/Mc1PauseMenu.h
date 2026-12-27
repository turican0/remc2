#pragma once

// port: the pause menu of P and the dialog of Esc as in MC2 (DrawPauseMenu_2FD90, DrawOkCancelMenu_30A60,
// DrawInGameOptionsMenu_30050, DrawVolumeSettings_303D0, DrawPauseMenuPopUps_87860): Save / Load Level
// (Mc1Rewind), the sound and the music volume, the options of MC1 (its F1-F9), the help popups. The sprites are
// PNG of enhancedassets/MC1/graphics/menu, the texts enhancedassets/MC1/languages (both from MC2,
// remc1/tools/export_mc2_menu.py); the mouse as in the spells mode (the arrow, the window keeps it)

const char* Mc1PausedText(); // "PAUSED!" of the original, translated in the further languages
void Mc1OpenPauseMenu(); // P (16B00): the pause, the sound and the music stop
void Mc1OpenAbandonDialog(); // Esc: "Abandon level?"
bool Mc1TakeAbandon(); // the OK of the dialog: the commands of Esc in the next frame (once)
void Mc1PauseMenuFrame(); // a frame of the pause: the input of the menu, the game and the menu drawn
void Mc1PauseMenuReplayEnded(); // Load Level replayed: the pause menu again
void Mc1DrawRewindProgress(); // the text while Load Level replays
