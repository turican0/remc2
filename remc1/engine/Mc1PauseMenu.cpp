#include "Mc1PauseMenu.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "Mc1Entity.h"
#include "Mc1Files.h"
#include "Mc1Frame.h"
#include "Mc1Game.h"
#include "Mc1Graphics.h"
#include "Mc1Hmi.h"
#include "Mc1Input.h"
#include "Mc1Panel.h"
#include "Mc1PlayerEvents.h"
#include "Mc1Rewind.h"
#include "Mc1Screen.h"
#include "Mc1Shared.h"
#include "Mc1Sound.h"
#include "../../remc2/portability/port_filesystem.h"
#include "../../remc2/portability/port_sdl_vga_mouse.h"
#include "../../remc2/utilities/BitmapIO.h"

// the sprites of MC2 HSPRD0-0 (day): 168-170 the row of the options, 171-173 the frame of a popup, 174-178 the
// pause menu, 257 / 258 OK and Cancel
enum MenuSpriteIndex {
	RowLeft, RowMiddle, RowRight, FrameCorner, FrameSide, FrameTop,
	PauseSave, PauseLoad, PauseSound, PauseMusic, PauseOptions, ButtonOk, ButtonCancel, MenuSpriteCount
};
static const char* const menuSpriteNames[MenuSpriteCount] = {
	"row_left", "row_middle", "row_right", "frame_corner", "frame_side", "frame_top",
	"pause_save", "pause_load", "pause_sound", "pause_music", "pause_options", "button_ok", "button_cancel"
};
// the sizes of MC2 when a PNG is missing
static const int menuSpriteSizes[MenuSpriteCount][2] = {
	{ 19, 18 }, { 12, 18 }, { 16, 18 }, { 16, 12 }, { 16, 14 }, { 32, 10 },
	{ 102, 32 }, { 102, 32 }, { 51, 32 }, { 51, 32 }, { 102, 32 }, { 50, 32 }, { 50, 32 }
};

typedef struct {
	int width; // drawn: the size of the PNG times the scale of the UI
	int height;
	int baseWidth; // the PNG (pixels, rgba)
	int baseHeight;
	std::vector<uint8_t> rgba; // empty: the PNG is missing, a box is drawn
	std::vector<int16_t> pixels; // the colours of the palette, -1 transparent
} Type_MenuSprite;

enum class MenuState { Closed, Pause, Options, Dialog };
// the dialogs as SelectedMenuItem_38546 of MC2
constexpr int dialogAbandon = 1;
constexpr int dialogLoad = 2;
constexpr int dialogSave = 3;

constexpr int optionsRowHeight = 18; // OPTIONS_MENU_BTN_HEIGHT
constexpr int optionsOkWidth = 82; // OPTIONS_MENU_BTN_WIDTH
constexpr int optionsMinWidth = 202; // port: the narrowest options menu (times the UI scale), wider with a longer text
constexpr int optionsCount = 9;

static Type_MenuSprite menuSprites[MenuSpriteCount];
static bool spritesLoaded = false;
static uint64_t spritesPalette = 0;
static uint8_t darkColors[256];
static std::map<std::string, std::string> menuTexts;
static int menuTextsLanguage = -1;
static MenuState menuState = MenuState::Closed;
static int dialog = 0;
static MenuState dialogBack = MenuState::Closed;
static bool abandonPending = false;
static bool loadAvailable = false;
static int volumeHeld = 0; // 1 the sound, 2 the music (volumeKeyHeld_38591)
static int32_t soundVolume = 127;
static int32_t musicVolume = 127;
static int uiScale = 1; // Mc1UiScale: the menu scaled as the UI of MC2 (1 at 640x480 and 320x200)

static Type_Mc1Player_340B& CurrentPlayer()
{
	return mc1State_AE400_AE3F0->players_0x340B_13323[mc1State_AE400_AE3F0->currentPlayer_0x08_8];
}

// ---- the screen: the coordinates of the mouse (640 wide, 400 / 480 high), the pixels of 320x200 half of them ----

static bool LowResMenu()
{
	return (*videoMode_12F02E_12F01E & 1) != 0;
}

static int Divisor()
{
	return LowResMenu() ? 2 : 1;
}

static int MenuWidth()
{
	return (int)*screenWidth_12EFF0_12EFE0 * Divisor();
}

static int MenuHeight()
{
	return (int)*screenHeight_12EFF8_12EFE8 * Divisor();
}

// port: as MC2 (GetPauseMenuCoordinates_2FFE0 and the rest) the menu in the middle of the screen at any resolution,
// the sizes times the scale of the UI
static int Scaled(int value)
{
	return value * uiScale;
}

static void UpdateScale()
{
	const bool originalSize = LowResMenu() || *screenWidth_12EFF0_12EFE0 < 640 || *screenHeight_12EFF8_12EFE8 < 480;
	uiScale = originalSize ? 1 : (std::max)(1, (int)Mc1UiScale());
	for (Type_MenuSprite& sprite : menuSprites)
	{
		sprite.width = sprite.baseWidth * uiScale;
		sprite.height = sprite.baseHeight * uiScale;
	}
}

static void PutPixel(int x, int y, uint8_t color)
{
	if (x < 0 || y < 0 || x >= (int)*screenWidth_12EFF0_12EFE0 || y >= (int)*screenHeight_12EFF8_12EFE8)
		return;
	(*workScreen_12EFF4_12EFE4)[y * *screenWidth_12EFF0_12EFE0 + x] = color;
}

static void FillRect(int x, int y, int width, int height, uint8_t color)
{
	const int d = Divisor();
	for (int py = y / d; py < (y + height) / d; py++)
		for (int px = x / d; px < (x + width) / d; px++)
			PutPixel(px, py, color);
}

// ColorizeScreen_2E790 with the colour 0: darker
static void DarkenRect(int x, int y, int width, int height)
{
	const int d = Divisor();
	for (int py = y / d; py < (y + height) / d; py++)
		for (int px = x / d; px < (x + width) / d; px++)
			if (px >= 0 && py >= 0 && px < (int)*screenWidth_12EFF0_12EFE0 && py < (int)*screenHeight_12EFF8_12EFE8)
			{
				uint8_t& pixel = (*workScreen_12EFF4_12EFE4)[py * *screenWidth_12EFF0_12EFE0 + px];
				pixel = darkColors[pixel];
			}
}

static void DrawLine(int x1, int y1, int x2, int y2, uint8_t color)
{
	const int d = Divisor();
	x1 /= d;
	y1 /= d;
	x2 /= d;
	y2 /= d;
	const int dx = abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
	const int dy = -abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
	int error = dx + dy;
	while (true)
	{
		PutPixel(x1, y1, color);
		if (x1 == x2 && y1 == y2)
			break;
		const int e2 = 2 * error;
		if (e2 >= dy)
		{
			error += dy;
			x1 += sx;
		}
		if (e2 <= dx)
		{
			error += dx;
			y1 += sy;
		}
	}
}

static uint8_t Color(int rgb)
{
	return colorLookup_AD168_AD158[rgb];
}

// the texts (5A180) are in the coordinates of the mouse in both modes. The font (font1) is 4x7, half of HFONT3 (8x14)
// MC2 draws its menu with at 640x480: doubled in the 640 UI as the size of MC2, unscaled in the low res modes, where
// 5A180 draws it 1:1 (in 320x200 its pixels are 2 of the mouse coordinates)
static int TextScale()
{
	return LowResMenu() ? 1 : 2 * uiScale;
}

static int TextWidth(const char* text)
{
	int width = 0;
	for (const uint8_t* c = (const uint8_t*)text; *c; c++)
		width += *c == ' ' ? GetSpaceWidth_5A3A0_5A8B0() : currentFont_AE44C_AE43C[*c + 1].width_4;
	return width * TextScale();
}

static int LineHeight()
{
	return GetLineHeight_5A3B0_5A8C0() * TextScale();
}

static void DrawMenuText(const char* text, int x, int y, uint8_t color)
{
	DrawText_5A180_5A690(text, x, y, color, (uint8_t)(2 * uiScale));
}

// ---- the sprites: the PNG to the palette of the game (nearest colour, alpha < 128 transparent) ----

static uint64_t PaletteHash()
{
	uint64_t hash = 0xCBF29CE484222325ull;
	if (palette_AE428_AE418)
		for (int i = 0; i < 768; i++)
			hash = (hash ^ palette_AE428_AE418[i]) * 0x100000001B3ull;
	return hash;
}

static uint8_t NearestColor(int red, int green, int blue)
{
	// the palette has 6 bits
	const uint8_t* palette = palette_AE428_AE418;
	int best = 0;
	int bestDistance = 0x7FFFFFFF;
	for (int i = 0; i < 256; i++)
	{
		const int dr = red - palette[i * 3] * 255 / 63;
		const int dg = green - palette[i * 3 + 1] * 255 / 63;
		const int db = blue - palette[i * 3 + 2] * 255 / 63;
		const int distance = dr * dr * 3 + dg * dg * 4 + db * db * 2;
		if (distance < bestDistance)
		{
			bestDistance = distance;
			best = i;
		}
	}
	return (uint8_t)best;
}

static void PrepareSprites()
{
	if (!spritesLoaded)
	{
		spritesLoaded = true;
		const std::string folder = GetSubDirectoryPath("MC1/graphics/menu");
		for (int i = 0; i < MenuSpriteCount; i++)
		{
			Type_MenuSprite& sprite = menuSprites[i];
			sprite.baseWidth = menuSpriteSizes[i][0];
			sprite.baseHeight = menuSpriteSizes[i][1];
			RGBAImage image;
			const std::string path = folder + "/" + menuSpriteNames[i] + ".png";
			if (!folder.empty() && BitmapIO::ReadImagePNG(path.c_str(), image) && image.width > 0 && image.height > 0)
			{
				sprite.baseWidth = image.width;
				sprite.baseHeight = image.height;
				sprite.rgba = image.pixels;
			}
		}
	}
	UpdateScale();
	const uint64_t palette = PaletteHash();
	if (palette == spritesPalette || !palette_AE428_AE418)
		return;
	spritesPalette = palette;
	std::map<uint32_t, uint8_t> nearest;
	for (Type_MenuSprite& sprite : menuSprites)
	{
		sprite.pixels.assign((size_t)sprite.baseWidth * sprite.baseHeight, -1);
		if (sprite.rgba.empty())
			continue;
		for (size_t i = 0; i < sprite.pixels.size(); i++)
		{
			const uint8_t* rgba = &sprite.rgba[i * 4];
			if (rgba[3] < 128)
				continue;
			const uint32_t key = rgba[0] | (rgba[1] << 8) | (rgba[2] << 16);
			auto found = nearest.find(key);
			if (found == nearest.end())
				found = nearest.emplace(key, NearestColor(rgba[0], rgba[1], rgba[2])).first;
			sprite.pixels[i] = found->second;
		}
	}
	for (int i = 0; i < 256; i++)
		darkColors[i] = NearestColor(palette_AE428_AE418[i * 3] * 255 / 126, palette_AE428_AE418[i * 3 + 1] * 255 / 126,
			palette_AE428_AE418[i * 3 + 2] * 255 / 126);
}

static void DrawSprite(int index, int x, int y)
{
	const Type_MenuSprite& sprite = menuSprites[index];
	const int d = Divisor();
	if (sprite.rgba.empty())
	{
		// no PNG: a grey box
		FillRect(x, y, sprite.width, sprite.height, Color(0x666));
		FillRect(x + Scaled(2), y + Scaled(2), sprite.width - Scaled(4), sprite.height - Scaled(4), Color(0x333));
		return;
	}
	for (int sy = 0; sy < sprite.height; sy += d)
		for (int sx = 0; sx < sprite.width; sx += d)
		{
			const int16_t pixel = sprite.pixels[(sy / uiScale) * sprite.baseWidth + sx / uiScale];
			if (pixel >= 0)
				PutPixel((x + sx) / d, (y + sy) / d, (uint8_t)pixel);
		}
}

// ---- the texts: of MC2 (enhancedassets/MC1/languages/menu_<e f g i>.txt, cp437), English when missing ----

static const char* MenuText(const char* key)
{
	const int language = mc1Settings_AE408_AE3F8->language_0x97_151;
	if (language != menuTextsLanguage)
	{
		menuTextsLanguage = language;
		menuTexts = {
			{ "abandon", "Abandon level." }, { "load", "Load Level" }, { "save", "Save Level" }, { "paused", "Paused!" },
			{ "music", "Music Volume" }, { "sound", "Sound Volume" }, { "options", "Options" }, { "failed", "Failed" },
		};
		static const char letters[4] = { 'e', 'f', 'g', 'i' };
		const std::string path = GetSubDirectoryPath("MC1/languages") + "/menu_" + letters[language & 3] + ".txt";
		if (FILE* file = fopen(path.c_str(), "rb"))
		{
			char line[0x100];
			while (fgets(line, sizeof(line), file))
			{
				line[strcspn(line, "\r\n")] = 0;
				char* equal = strchr(line, '=');
				if (line[0] == '#' || !equal)
					continue;
				*equal = 0;
				menuTexts[line] = equal + 1;
			}
			fclose(file);
		}
	}
	return menuTexts[key].c_str();
}

// ---- the layout ----

// GetPauseMenuCoordinates_2FFE0: the column of 4 rows in the middle, 60 higher
static void PauseMenuCoordinates(int& x, int& y, int& width, int& height)
{
	width = menuSprites[PauseOptions].width + Scaled(2);
	height = menuSprites[PauseOptions].height;
	x = ((MenuWidth() - width) / 2) & ~1;
	y = ((MenuHeight() - 4 * height) / 2 - Scaled(60)) & ~1;
}

// GetOkayCancelButtonPositions_30BE0
static void DialogCoordinates(int& x, int& y)
{
	x = MenuWidth() / 2 - menuSprites[ButtonOk].width;
	y = MenuHeight() / 2 - menuSprites[ButtonOk].height;
}

static bool MouseIn(int x, int y, int width, int height)
{
	const int mouseX = mousePos_9AD90_9AD90->x;
	const int mouseY = mousePos_9AD90_9AD90->y;
	return mouseX >= x && mouseX < x + width && mouseY >= y && mouseY < y + height;
}

// the item of the pause menu under the mouse (ReadPauseMenuEvents_197F0): 0 save, 1 load, 2 sound, 3 music,
// 4 options, -1 none
static int PauseMenuItem()
{
	int x, y, width, height;
	PauseMenuCoordinates(x, y, width, height);
	if (!MouseIn(x, y, width, 4 * height))
		return -1;
	const int row = (mousePos_9AD90_9AD90->y - y) / height;
	if (row < 2)
		return row;
	if (row == 2)
		return mousePos_9AD90_9AD90->x < x + width / 2 ? 2 : 3;
	return 4;
}

// ---- the options: the F1-F9 of MC1 (16B00), the text of the state it shows ----

static bool OptionEnabled(int option)
{
	const Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	switch (option)
	{
	case 0: return byte_939E4_939E4 != 0;
	case 1: return byte_939CC_939CC != 0;
	case 2: return !(mc1Settings_AE408_AE3F8->flags_0x00_0 & 0x10) && !Mc1InputRecording();
	case 3: return state->options_0x21AD_8621[8] != 0;
	case 4: return state->options_0x21AD_8621[0] != 0;
	case 5: return state->options_0x21AD_8621[2] != 0 && skyData_AE3D8_AE3C8;
	case 6: return state->options_0x21AD_8621[1] != 0;
	case 7: return true;
	case 8: return state->options_0x21AD_8621[7] != 0;
	}
	return false;
}

static const char* OptionText(int option)
{
	const Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	int text = 0;
	switch (option)
	{
	case 0: text = byte_939E5_939E5 ? 75 : 76; break;
	case 1: text = byte_939CD_939CD ? 77 : 78; break;
	case 2: text = 63 + mc1Settings_AE408_AE3F8->speedIndex_0x96_150 % 3; break;
	case 3: text = state->soften_0x219D_8605 ? 41 : 42; break;
	case 4: text = state->reflections_0x2195_8597 ? 39 : 40; break;
	case 5: text = state->sky_0x2197_8599 ? 43 : 44; break;
	case 6: text = state->shadows_0x2196_8598 ? 37 : 38; break;
	case 7: text = state->map_0x2199_8601 ? 45 : 46; break;
	case 8: text = state->blur_0x219C_8604 == 1 ? 49 : state->blur_0x219C_8604 == 2 ? 50 : 51; break;
	}
	const char* string = (const char*)textPointers_AE238_AE228[text];
	return string ? string : "";
}

// the F key of the option through 16B00 (its message to the player as well)
static void ToggleOption(int option)
{
	Type_Mc1PlayerInput& input = mc1State_AE400_AE3F0->playerInputs_0x7413_29715[mc1State_AE400_AE3F0->currentPlayer_0x08_8];
	const uint8_t command = input.command_0x00_0;
	input.command_0x00_0 = 0;
	*lastKey_12EF70_12EF60 = (uint8_t)(0x3B + option);
	FunctionKeys_16B00_16B00();
	*lastKey_12EF70_12EF60 = 0;
	input.command_0x00_0 = command;
	// the music of F2 waits for the end of the pause
	if (option == 1 && byte_939CD_939CD)
		StopMusic_20E60_20E60();
}

static int RowHeight()
{
	return Scaled(optionsRowHeight);
}

static int OkWidth()
{
	return Scaled(optionsOkWidth);
}

static void OptionsCoordinates(int& x, int& y, int& width)
{
	width = LowResMenu() ? optionsMinWidth / 2 : Scaled(optionsMinWidth); // halved in the low res modes
	for (int i = 0; i < optionsCount; i++)
		width = (std::max)(width, TextWidth(OptionText(i)) + Scaled(40));
	x = (MenuWidth() - width) / 2;
	y = (MenuHeight() - (optionsCount + 1) * RowHeight() - Scaled(4)) / 2;
}

// ---- open, close ----

static void SetMenuCursor(bool menu)
{
	if (menu || CurrentPlayer().mode_0x44A_1098 == 2)
		SetCursor_5C05C_5C56C(pointersIndex[1]);
	else
	{
		SetCursor_5C05C_5C56C(pointersIndex[0]);
		SetCenterMouse_59720_59C30();
	}
}

// The mapped keys (the moves, the spell menu) are other keys in the scene of the menu: let go there, the ones held as it
// opened would stay down after it
static void ReleaseFlightKeys()
{
	if (sdlInputLocked)
		return;
	for (const uint8_t scanCode : { 0x48, 0x50, 0x4B, 0x4D, 0x1D }) // the arrows, Ctrl
		(*pressedKeys_12EEF0_12EEE0)[scanCode] = 0;
}

static void Pause()
{
	Type_Mc1Settings_AE408_AE3F8* settings = mc1Settings_AE408_AE3F8;
	if (!(settings->flags_0x00_0 & 0x10000))
	{
		settings->flags_0x00_0 |= 0x10000;
		if (byte_939E5_939E5)
			StopAllSamples_5D010_5D520();
		if (byte_939CD_939CD)
			StopMusic_20E60_20E60();
		ReleaseFlightKeys();
	}
	Mc1UpdateScene();
	SetMenuCursor(true);
	*mouseLeftPressed_12EFDE_12EFCE = 0;
	*mouseRightPressed_12EFDC_12EFCC = 0;
}

static void ClosePause(bool music)
{
	menuState = MenuState::Closed;
	volumeHeld = 0;
	mc1Settings_AE408_AE3F8->flags_0x00_0 &= ~0x10000u;
	Mc1UpdateScene();
	if (music && byte_939CD_939CD)
		PlayMusic_5D290_5D7A0((int16_t)mc1State_AE400_AE3F0->levelVariant_0x240_576);
	SetMenuCursor(false);
	*mouseLeftPressed_12EFDE_12EFCE = 0;
	*mouseRightPressed_12EFDC_12EFCC = 0;
}

static void ShowPauseMenu()
{
	menuState = MenuState::Pause;
	loadAvailable = Mc1RewindCanLoad();
}

void Mc1OpenPauseMenu()
{
	if (Mc1RewindReplaying())
		return;
	Pause();
	ShowPauseMenu();
}

void Mc1OpenAbandonDialog()
{
	if (Mc1RewindReplaying())
		return;
	Pause();
	menuState = MenuState::Dialog;
	dialog = dialogAbandon;
	dialogBack = MenuState::Closed;
}

bool Mc1TakeAbandon()
{
	const bool abandon = abandonPending;
	abandonPending = false;
	return abandon;
}

void Mc1PauseMenuReplayEnded()
{
	char text[0x40];
	snprintf(text, sizeof(text), "%s:%s.", MenuText("load"), "OK");
	Mc1ShowMessage(text);
	Pause();
	ShowPauseMenu();
}

// ---- the input ----

static void DialogInput(uint8_t key, bool click)
{
	int x, y;
	DialogCoordinates(x, y);
	bool ok = key == 0x1C;
	bool cancel = key == 0x01;
	if (click)
	{
		ok = MouseIn(x, y, menuSprites[ButtonOk].width, menuSprites[ButtonOk].height);
		cancel = MouseIn(x + menuSprites[ButtonOk].width, y, menuSprites[ButtonCancel].width, menuSprites[ButtonCancel].height);
	}
	if (!ok && !cancel)
		return;
	char text[0x40];
	if (ok && dialog == dialogAbandon)
	{
		// ToggleSpellMenu_18B30: the commands of Esc (Mc1TakeAbandon)
		abandonPending = true;
		ClosePause(false);
		return;
	}
	if (ok && dialog == dialogSave)
	{
		snprintf(text, sizeof(text), "%s:%s.", MenuText("save"), Mc1RewindSave() ? "OK" : MenuText("failed"));
		Mc1ShowMessage(text);
	}
	if (ok && dialog == dialogLoad)
	{
		if (Mc1RewindLoad())
		{
			// the frames up to the save replayed fast, then the pause menu again (Mc1PauseMenuReplayEnded)
			ClosePause(false);
			SetCursor_5C05C_5C56C(pointersIndex[0]);
			return;
		}
		snprintf(text, sizeof(text), "%s:%s.", MenuText("load"), MenuText("failed"));
		Mc1ShowMessage(text);
	}
	if (dialogBack == MenuState::Closed)
		ClosePause(true);
	else
		ShowPauseMenu();
}

static void PlayVolumeTestSound()
{
	constexpr int16_t sound = 0x0E;
	for (uint16_t slot = 0; slot < 32; slot++)
		if (sampleOwners_CBFF0_CBFE0[slot][0] == 0 && sampleOwners_CBFF0_CBFE0[slot][1] == sound &&
			!sosDIGISampleDone_651F8_65708(digiDriver_CC140_CC130, slot))
			return;
	PlaySample_5D610_5DB20(0, sound);
}

static void VolumeFromMouse()
{
	int x, y, width, height;
	PauseMenuCoordinates(x, y, width, height);
	const int barWidth = width - Scaled(2 + 12);
	int volume = (mousePos_9AD90_9AD90->x - (x + Scaled(6))) * 127 / barWidth;
	volume = volume < 0 ? 0 : volume > 127 ? 127 : volume;
	if (volumeHeld == 1 && volume != soundVolume)
	{
		soundVolume = volume;
		Mc1SetSoundVolume(soundVolume);
	}
	if (volumeHeld == 1)
		PlayVolumeTestSound();
	if (volumeHeld == 2 && volume != musicVolume)
	{
		musicVolume = volume;
		Mc1SetMusicVolume(musicVolume);
	}
}

static void PauseInput(uint8_t key, bool click)
{
	if (volumeHeld)
	{
		// ChangeSoundLevel_19CA0: the volume by the mouse while the button is held, the music heard meanwhile
		VolumeFromMouse();
		if (!*mouseLeftDown_12EFE4_12EFD4 && !*mouseRightDown_12EFE2_12EFD2)
		{
			if (volumeHeld == 2 && byte_939CD_939CD)
				StopMusic_20E60_20E60();
			volumeHeld = 0;
		}
		return;
	}
	if (key == 0x01 || key == 0x19)
	{
		// Esc, P: the game goes on
		ClosePause(true);
		return;
	}
	if (!click)
		return;
	switch (PauseMenuItem())
	{
	case 0:
		if (Mc1RewindCanSave())
		{
			menuState = MenuState::Dialog;
			dialog = dialogSave;
			dialogBack = MenuState::Pause;
		}
		break;
	case 1:
		if (loadAvailable)
		{
			menuState = MenuState::Dialog;
			dialog = dialogLoad;
			dialogBack = MenuState::Pause;
		}
		break;
	case 2:
	case 3:
	{
		const int item = PauseMenuItem();
		if (item == 2 ? !byte_939E4_939E4 : !byte_939CC_939CC)
			break;
		volumeHeld = item == 2 ? 1 : 2;
		// SetSoundEffectAndMusicLevelCoordinates_19D60: the mouse to the volume on the bar
		int x, y, width, height;
		PauseMenuCoordinates(x, y, width, height);
		const int volume = volumeHeld == 1 ? soundVolume : musicVolume;
		SetMousePosition_59750_59C60((int16_t)(volume * (width - Scaled(2 + 12)) / 127 + Scaled(6) + x), (int16_t)(9 * height / 2 + y));
		if (volumeHeld == 2 && byte_939CD_939CD)
			PlayMusic_5D290_5D7A0((int16_t)mc1State_AE400_AE3F0->levelVariant_0x240_576);
		break;
	}
	case 4:
		menuState = MenuState::Options;
		break;
	}
}

static void OptionsInput(uint8_t key, bool click)
{
	if (key == 0x01 || key == 0x1C)
	{
		ShowPauseMenu();
		return;
	}
	if (!click)
		return;
	int x, y, width;
	OptionsCoordinates(x, y, width);
	for (int i = 0; i < optionsCount; i++)
		if (MouseIn(x, y + i * RowHeight(), width, RowHeight()) && OptionEnabled(i))
			ToggleOption(i);
	if (MouseIn(x + (width - OkWidth()) / 2, y + optionsCount * RowHeight() + Scaled(4), OkWidth(), RowHeight()))
		ShowPauseMenu();
}

// ---- the drawing ----

// DrawTextboxFrame_89690 and the rest of DrawPauseMenuPopUps_87860: the text in a darker frame, a line to the item
static void DrawPopup(const char* text, int sourceX, int sourceY)
{
	const int charHeight = Scaled(14);
	const int textWidth = TextWidth(text);
	const int textHeight = charHeight;
	// ComputeTextboxSizes_89830, ConstrainTextboxSizes_89520 (40-600, 80-260 of 400; scaled: 80 * scale from the top,
	// 40 * scale from the sides as MC2)
	const int maxX = MenuWidth() - Scaled(40);
	const int minY = uiScale > 1 ? Scaled(80) : 80 * MenuHeight() / 400;
	const int maxY = uiScale > 1 ? MenuHeight() - Scaled(140) : 260 * MenuHeight() / 400;
	int centerX = sourceX + Scaled(25);
	if (maxX < sourceX + Scaled(135))
		centerX = sourceX - Scaled(135);
	int centerY = sourceY - Scaled(94);
	if (centerY + Scaled(28) < minY)
		centerY = sourceY + Scaled(66);
	int textX = centerX - textWidth / 2;
	int textY = centerY - textHeight / 2;
	const Type_MenuSprite& corner = menuSprites[FrameCorner];
	const Type_MenuSprite& side = menuSprites[FrameSide];
	const Type_MenuSprite& top = menuSprites[FrameTop];
	if (textX < Scaled(40) + corner.width)
		textX = Scaled(40) + corner.width;
	if (textY < minY + corner.height)
		textY = minY + corner.height;
	if (textX + textWidth >= maxX)
		textX = maxX - textWidth;
	if (textY + textHeight >= maxY)
		textY = maxY - textHeight;
	centerX = textX + textWidth / 2;
	centerY = textY + textHeight / 2;
	// ComputeFrameSizes_89980
	const int frameWidth = top.width * ((top.width - 1 + textWidth + Scaled(8)) / top.width);
	const int frameX = textX - (frameWidth - textWidth) / 2;
	const int frameHeight = (side.height - 1 + textHeight) / side.height * side.height + 2 * (corner.height - top.height);
	const int frameY = textY - (frameHeight - textHeight) / 2;
	// ComputeTextboxLine_898A0
	int lineX = sourceX < frameX - Scaled(30) ? frameX - Scaled(2) : sourceX <= frameX + frameWidth + Scaled(30) ? centerX : frameX + frameWidth;
	int lineY = sourceY < frameY - Scaled(30) ? frameY - Scaled(2) : sourceY > frameY + frameHeight + Scaled(30) ? frameY + frameHeight : centerY;
	DarkenRect(frameX, frameY, frameWidth, frameHeight);
	DrawMenuText(text, textX, textY + (textHeight - LineHeight()) / 2, Color(0xFFF));
	if (lineX != centerX || lineY != centerY)
	{
		DrawLine(sourceX, sourceY, lineX, lineY, Color(0x000));
		DrawLine(sourceX + Divisor(), sourceY, lineX + Divisor(), lineY, Color(0xF00));
	}
	const int beginX = frameX - side.width;
	const int endX = frameX + frameWidth;
	const int beginY = frameY - top.height;
	DrawSprite(FrameCorner, beginX, beginY);
	DrawSprite(FrameCorner, endX, beginY);
	int indexY = beginY + corner.height;
	for (int i = 0; i < textHeight / charHeight; i++, indexY += side.height)
	{
		DrawSprite(FrameSide, beginX, indexY);
		DrawSprite(FrameSide, endX, indexY);
	}
	DrawSprite(FrameCorner, beginX, indexY);
	DrawSprite(FrameCorner, endX, indexY);
	for (int i = beginX + side.width; i < endX; i += top.width)
	{
		DrawSprite(FrameTop, i, beginY);
		DrawSprite(FrameTop, i, frameY + frameHeight);
	}
}

// DrawVolumeSettings_303D0: the bar under the menu
static void DrawVolume()
{
	int x, y, width, height;
	PauseMenuCoordinates(x, y, width, height);
	const int volume = volumeHeld == 1 ? soundVolume : musicVolume;
	const uint8_t back = Color(0x642);
	const uint8_t light = Color(0xA86);
	const uint8_t dark = Color(0x321);
	const int u = uiScale;
	width -= 2 * u;
	y += 4 * height;
	FillRect(x, y, width, 24 * u, back);
	FillRect(x, y, width, 2 * u, light);
	FillRect(x, y + 22 * u, width, 2 * u, dark);
	FillRect(x, y, 2 * u, 22 * u, light);
	FillRect(x + width - 2 * u, y, 2 * u, 24 * u, dark);
	FillRect(x + 4 * u, y + 4 * u, width - 8 * u, 16 * u, back);
	FillRect(x + 4 * u, y + 4 * u, width - 8 * u, 2 * u, dark);
	FillRect(x + 4 * u, y + 18 * u, width - 8 * u, 2 * u, light);
	FillRect(x + 4 * u, y + 4 * u, 2 * u, 14 * u, dark);
	FillRect(x + width - 6 * u, y + 4 * u, 2 * u, 16 * u, light);
	FillRect(x + 6 * u, y + 6 * u, width - 12 * u, 12 * u, Color(0x000));
	FillRect(x + 6 * u, y + 6 * u, volume * (width - 12 * u) / 127, 12 * u, Color(0xFA0));
}

static void DrawPauseMenu()
{
	int x, y, width, height;
	PauseMenuCoordinates(x, y, width, height);
	DrawSprite(PauseSave, x, y);
	if (!Mc1RewindCanSave())
		for (int i = 0; i < 2; i++)
			DarkenRect(x, y, width - Scaled(2), height);
	DrawSprite(PauseLoad, x, y + height);
	if (!loadAvailable)
		for (int i = 0; i < 2; i++)
			DarkenRect(x, y + height, width - Scaled(2), height);
	DrawSprite(PauseSound, x, y + 2 * height);
	if (!byte_939E4_939E4)
		for (int i = 0; i < 2; i++)
			DarkenRect(x, y + 2 * height, menuSprites[PauseSound].width, height);
	DrawSprite(PauseMusic, x + menuSprites[PauseSound].width, y + 2 * height);
	if (!byte_939CC_939CC)
		for (int i = 0; i < 2; i++)
			DarkenRect(x + menuSprites[PauseSound].width, y + 2 * height, menuSprites[PauseMusic].width, height);
	DrawSprite(PauseOptions, x, y + 3 * height);
	if (volumeHeld)
	{
		DrawVolume();
		return;
	}
	// SetPauseMenuCoordinates_87970: the points of the lines of the popups
	static const char* const keys[5] = { "save", "load", "sound", "music", "options" };
	const int item = PauseMenuItem();
	if (item < 0)
		return;
	const int sourceX = item == 2 ? x + width / 2 - Scaled(12) : x + width - Scaled(12);
	const int sourceY = y + (item < 2 ? item : item < 4 ? 2 : 3) * height + Scaled(6);
	DrawPopup(MenuText(keys[item]), sourceX, sourceY);
}

static void DrawRow(int x, int y, int width)
{
	// the middle first: its last piece may reach into the right end, drawn over it (the middle is narrower than the end)
	const int right = x + width - menuSprites[RowRight].width;
	for (int i = x + menuSprites[RowLeft].width; i < right; i += menuSprites[RowMiddle].width)
		DrawSprite(RowMiddle, i, y);
	DrawSprite(RowLeft, x, y);
	DrawSprite(RowRight, right, y);
}

static void DrawOptions()
{
	int x, y, width;
	OptionsCoordinates(x, y, width);
	for (int i = 0; i < optionsCount; i++, y += RowHeight())
	{
		DrawRow(x, y, width);
		const char* text = OptionText(i);
		const uint8_t color = !OptionEnabled(i) ? Color(0x888) : MouseIn(x, y, width, RowHeight()) ? Color(0xF00) : Color(0xFFF);
		DrawMenuText(text, x + (width - TextWidth(text)) / 2, y + (RowHeight() - LineHeight()) / 2, color);
	}
	const int okX = x + (width - OkWidth()) / 2;
	y += Scaled(4);
	DrawRow(okX, y, OkWidth());
	DrawMenuText("OK", okX + (OkWidth() - TextWidth("OK")) / 2, y + (RowHeight() - LineHeight()) / 2,
		MouseIn(okX, y, OkWidth(), RowHeight()) ? Color(0xF00) : Color(0xFFF));
}

static void DrawDialog()
{
	int x, y;
	DialogCoordinates(x, y);
	const char* key = dialog == dialogAbandon ? "abandon" : dialog == dialogLoad ? "load" : "save";
	std::string text = MenuText(key);
	if (!text.empty() && text.back() == '.')
		text.pop_back();
	text += "?";
	// the colour blinking (colorIndex_121[4] of MC2)
	const int level = mc1Settings_AE408_AE3F8->colorIndex_0x5D_93[4] ? 0xF : 0xA;
	DrawMenuText(text.c_str(), MenuWidth() / 2 - TextWidth(text.c_str()) / 2, y - LineHeight() - Scaled(8), Color(level * 0x111));
	DrawSprite(ButtonOk, x, y);
	DrawSprite(ButtonCancel, x + menuSprites[ButtonOk].width, y);
}

void Mc1PauseMenuFrame()
{
	if (menuState == MenuState::Closed)
	{
		// the pause of the original without the menu (P while the replay of Load ran): back to the menu
		Pause();
		ShowPauseMenu();
	}
	Mc1UpdateScene();
	PrepareSprites();
	SetFont_5A3C0_5A8D0(1);
	const uint8_t key = *lastKey_12EF70_12EF60;
	*lastKey_12EF70_12EF60 = 0;
	const bool click = *mouseLeftPressed_12EFDE_12EFCE || *mouseRightPressed_12EFDC_12EFCC;
	*mouseLeftPressed_12EFDE_12EFCE = 0;
	*mouseRightPressed_12EFDC_12EFCC = 0;
	switch (menuState)
	{
	case MenuState::Pause:
		PauseInput(key, click);
		break;
	case MenuState::Options:
		OptionsInput(key, click);
		break;
	case MenuState::Dialog:
		DialogInput(key, click);
		break;
	default:
		break;
	}
	if (!(mc1Settings_AE408_AE3F8->flags_0x00_0 & 0x10000))
		return;
	// port: the frames of the pause are not recorded, their drawing keeps the state (the panel counts its blinking)
	static std::vector<uint8_t> keptState;
	static std::vector<uint8_t> keptPlayerData;
	uint8_t* state = (uint8_t*)mc1State_AE400_AE3F0;
	keptState.assign(state, state + sizeof(*mc1State_AE400_AE3F0));
	keptPlayerData.assign(playerData_B7330_B7320, playerData_B7330_B7320 + sizeof(playerData_B7330_B7320));
	DrawFrame_20FB0_20FB0();
	memcpy(state, keptState.data(), keptState.size());
	memcpy(playerData_B7330_B7320, keptPlayerData.data(), keptPlayerData.size());
	PrepareSprites();
	SetFont_5A3C0_5A8D0(1);
	switch (menuState)
	{
	case MenuState::Pause:
		DrawPauseMenu();
		break;
	case MenuState::Options:
		DrawOptions();
		break;
	case MenuState::Dialog:
		DrawDialog();
		break;
	default:
		break;
	}
	BlendAndBlit_30B30_30B70();
}

void Mc1DrawRewindProgress()
{
	char text[0x40];
	snprintf(text, sizeof(text), "%s %d%%", MenuText("load"), Mc1RewindReplaying() ? Mc1RewindProgress() : Mc1PlayProgress());
	SetFont_5A3C0_5A8D0(1);
	UpdateScale();
	DrawMenuText(text, MenuWidth() / 2 - TextWidth(text) / 2, MenuHeight() / 2, Color(0xFFF));
}
