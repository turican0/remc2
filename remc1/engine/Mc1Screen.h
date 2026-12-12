#pragma once

#include <cstdint>

// MC1 screen, mouse and keyboard setup; the VGA layer itself (mode, palette, fades, cursor) is shared with remc2

extern uint8_t graphicsInitialized_93A84_93A84;
extern uint8_t highResScreen_90708_90708;
extern uint8_t savedScreenSize_90754_90754;
extern uint8_t stereoColors_B32A0_B3290[8][256];
extern uint16_t hiColors_B3AA0_B3A90[2][256];
extern uint8_t mc1BlitFps; // port: the fps of the game frame BlendAndBlit_30B30 blits (LockFps, the interpolation), else 0

void InitGraphics_44730_44A70();
void ShutdownGraphics_44840_44B80();
void ResetMouse_3F370_3F6B0();
void FreeCursorBuffers();
bool UsesGameResolutionScreen();
void SetGameVideoMode320x200AndPalette(uint8_t* palette);
void SetGameVideoMode640AndPalette(uint8_t* palette);
bool Mc1LowResScaledUiResolution(); // the game resolution isn't 320x200 / 640x480 and is narrower than 640 (as MC2; not in the regression tests)
bool Mc1LowResOnlyResolution();     // the same: no high res UI to change to
void Mc1UpdateLowResScaledUi();     // lowResScaledUi for the mode, in a level (after the mode toggled)
void Mc1BeginLevelScreen();         // before the level: lowResScaledUi in the 320x200 mode at such a resolution
void Mc1EndLevelScreen();           // after the level: back to 320x200 for the menus
uint32_t Mc1BlurBufferSize();       // the blur / second eye buffer of the 320x200 mode: 320x200, or the game resolution
void SetScreenModeAndPalette_315C0_31600();
void SetFullScreen_31A00_31A40();
void RestoreScreenSize_31A60_31AA0();
int32_t GetVesaInfo_61AB0_61FC0();
int32_t HasVesaMode_30D30_30D70(uint16_t mode);
void ClearScreenAndBlitVfx_5B500_5BA10();
// screen size 1: the red-blue stereo (the palette and the tables of 30B30), hicolor when there is VESA
void SetStereoScreen_31600_31640();
// the frame to the screen: red-blue of the two eyes with screen size 1, then the blit of the mode
void BlendAndBlit_30B30_30B70();
// the view port of the map mode (20FB0), size 10h
void SetMapViewPort_309D0_30A10(int32_t size);
// the palette of the game: faded in at the start of a level, the flashes by paletteSubMod (2-7)
void UpdatePalette_34690_34A50();
