#pragma once

#include <cstdint>

// 30D90 / 30DD0: the MC1 world drawn by the renderer of remc2 (the scene of MC1 set into what the renderer reads)
void DrawWorld_30D90_30DD0(uint8_t* screen, int posX, int posY, int16_t yaw, int16_t posZ, int16_t pitch, int16_t roll, int16_t fov);
void FreeMc1Renderer();
// port (HW renderer): the alpha of the screen over the 3D view of the GPU, set before the blit and reset after it
void Mc1HwAlphaBeforeBlit();
void Mc1HwAlphaAfterBlit();
// port (HW renderer): after a level the GPU stops drawing its 3D view (the polygons disposed, as MC2 ~GameRenderHW)
void Mc1HwEndLevel();
// port (HW renderer): the red-blue stereo (F10, screen size 1) is the GPU's anaglyph (as F11), not the software one
// (no stereo palette, no join of the eyes in 30B30)
bool Mc1HwAnaglyphStereo();
// port (HW renderer): a VR headset (OpenXR) is tracking: the head looks around (the view only) and the screen modes of
// F10 / Alt+H (red-blue stereo, stereogram, VFX1) are off
bool Mc1HwVr();
