#pragma once

#include <cstdint>
#include <string>

#include "Mc1GameState.h"
#include "Mc1Shared.h"

// MC1 and Hidden Worlds in one code base (mc1Variant); names carry the addresses of the original CARPET.EXE and HIDDEN.EXE

enum Mc1Variant : uint8_t {
	MC1_VARIANT_MC1 = 0,
	MC1_VARIANT_HW = 1,
};

extern Mc1Variant mc1Variant;
extern Type_Mc1State_AE400_AE3F0* mc1State_AE400_AE3F0;
extern Type_Mc1Settings_AE408_AE3F8* mc1Settings_AE408_AE3F8;
// port: the entities (not in the state +7463h), mc1EntityCount of them used: 1000 or more by mc1EntityLimit (int16
// indexes: 32767 at most)
extern Type_Mc1Entity* mc1Entities;
extern int32_t mc1EntityCount;
// port: the fixed creature chain (CreatureFollow_19550_19550, CreatureFollowLeader_1A390_1A390), mc1FollowFix of
// config.json, off as the original in the regression tests and with the input recorded in DOSBox
extern bool mc1FollowFixActive;
// port: the options of config.json that change the game, off as the original in the regression tests, with the input
// recorded in DOSBox and while recording for it:
// mc1FarActive, the alert range (UpdateCreatureAlert_54F80_554B0) by the view distance
extern bool mc1FarMoveActive;
// mc1VolcanoFix, the reused entity of the previous cloud not freed (VolcanoAction_25EC0_25EC0)
extern bool mc1VolcanoFixActive;
// mc1CastleFix, one castle of a wizard from more castle spells in flight (ProjectileToPlace_53B50_53E90)
extern bool mc1CastleFixActive;
// mc1DeadWizardManaFix, the mana balls not left to a freed entity (WizardManaAction_275C0_275C0)
extern bool mc1DeadWizardManaFixActive;
extern uint8_t* textPointers_AE238_AE228[80];
// the video mode is videoMode_12F02E_12F01E (Mc1Shared.h)
extern uint8_t byte_939CC_939CC;
extern uint8_t byte_939CD_939CD;
extern uint8_t byte_939E4_939E4;
extern uint8_t byte_939E5_939E5;
extern uint8_t menuDone_96880_96880;
extern uint8_t* vesaInfo_12F080_12F070;
extern uint8_t debugOption_AE45A_AE44A;
// port: -asgame, the level as started from the menu: -custom with the menu initialised and the English texts
// (TopProcedure_340B0 / 34470), at the first frame the flags of -custom cleared (GameFrame_34530_348F0)
extern uint8_t mc1AsGame;
// port: -loadslot <file>, a saved game (carpdd??.gam): with -asgame loaded after the menu is initialised, else the
// classic game (without -custom) with the menu replaced (RunMenu_4AB20_4AE60, as the REMC1_POKE of mkregression.py)
extern std::string mc1LoadSlot;
// port: the menu item 5 (the results after the level) set at the first frame (GameFrame_34530_348F0)
extern uint8_t mc1ResultsAfterLevel;
// port: --set_level <n> / --custom_level <file> of remc2 (as MC2 skipMenus): the level started once the language and the
// sound are set up, without the intros and the main menu, and the main menu after it (RunMenu_4AB20_4AE60)
extern uint8_t mc1StartLevelPending;
// port: --custom_level <file> (as MC2 LevelDecompress_533B0): the level data of the file (Type_Mc1Level_2F503, unpacked or
// RNC packed) instead of the level of levels.dat / ddlevels.dat (LoadLevelData_3E100_3E440) until the menu is back
extern std::string mc1CustomLevelPath;
extern uint8_t mc1CustomLevelActive;
// port: -menu, the game straight to the main menu without the intros (SkipSoundSetup)
extern uint8_t mc1StartInMenu;
// port: the outro played: the game started again in a new process with -menu (Mc1Main), the original ends
extern uint8_t mc1RestartToMenu;
extern uint8_t inputDevices_90B23_90B23;
extern uint8_t joystickFound_B7700_B76F0;
extern uint8_t byte_A9058_A9058;

int Main_404F0_40830(int argc, char** argv);
int TopProcedure_340B0(int argc, char** argv);
int TopProcedure_34470(int argc, char** argv);
void SkipMissingLevel_34070();
int16_t ProcessCommandLine_34DD0_35190(uint16_t argc, char** argv);
void Cleanup_34C60_35020();
void PrintStartTexts_5ACA0_5B1B0();
void PrintLoadingText_5AD10_5B220(const char* text);
void LoadGameData_34B00_34EC0();
void ToggleResolution_34C80_35040();
void InitGameData_34B40_34F00();
