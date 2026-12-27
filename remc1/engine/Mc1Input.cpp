#include "Mc1Input.h"

#include <cstdio>
#include <cstring>

#include "Mc1Entity.h"
#include "Mc1Files.h"
#include "Mc1Game.h"
#include "Mc1Level.h"
#include "Mc1Panel.h"
#include "Mc1PlayerEvents.h"
#include "Mc1Menu.h"
#include "Mc1Render.h"
#include "Mc1MenuSound.h"
#include "Mc1Movie.h"
#include "Mc1PauseMenu.h"
#include "Mc1PlayerEvents.h"
#include "Mc1Rewind.h"
#include "Mc1Save.h"
#include "Mc1Screen.h"
#include "Mc1Shared.h"
#include "Mc1Sound.h"
#include "Mc1TextureMaps.h"
#include "../../remc2/engine/Basic.h"
#include "../../remc2/engine/Vr.h"
#include "../../remc2/portability/port_filesystem.h"
#include "../../remc2/engine/read_config.h"
#include "../../remc2/portability/port_sdl_vga_mouse.h"
#include "../../remc2/shared/EventDispatcher.h"

// 9AD0C: the character of a scan code (UK keyboard); 70h-73h are a pointer (its value in DOSBox), 7Ch-7Fh the
// variable 9AD88 (0 or 1), no letter or digit there
const uint8_t scanCodeChars_9AD0C_9AD0C[128] = {
	0x00, 0x27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 0x08, 0x09,
	'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '[', ']', 0x0D, 0x00, 'A', 'S',
	'D', 'F', 'G', 'H', 'J', 'K', 'L', ';', 0x27, '#', 0x00, '\\', 'Z', 'X', 'C', 'V',
	'B', 'N', 'M', ',', '.', '/', 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2D, 0x00, 0x00, 0x00, 0x2B, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x2F, 0x00, 0x00, 0x28, 0x29, 0x2F, 0x2A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x2E, 0x0D, 0x00, 0x40, 0x01, 0xC8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

// 3FCA0: the joystick in the menus, the VFX1 head and the joystick in the game
uint8_t joyMenuMouse_90B20_90B20 = 0; // the mouse set to 0, 0 at the first menu frame
uint8_t joyLeftDown_90B21_90B21 = 0;
uint8_t joyRightDown_90B22_90B22 = 0;
int16_t joyMouseX_90B1C_90B1C = 0; // the mouse of the joystick from the centre
int16_t joyMouseY_90B1E_90B1E = 0;
int16_t vfxSamplesX_90B04_90B04[2];
int16_t vfxSamplesY_90B0C_90B0C[2];
int32_t vfxIndexX_90B18_90B18 = 0;
int32_t vfxIndexY_90B14_90B14 = 0;
uint8_t vfxTracking_9AD08_9AD08 = 0; // the VFX1 head tracker moves the mouse
int16_t vfxTrackerY_12EE9E_12EE8E = 0; // read by 5B210
int16_t vfxTrackerX_12EEA0_12EE90 = 0;

// the VFX1 driver code of MC1 is the one of MC2 (Vr.cpp): 5AF50 = 75650, 5B210 = 75910, 5B2B0 = 759B0;
// 9AD08 = E12EC (the head), 12EE9C-12EEA0 = 17D6CC; the CyberPuck (9AD09 = E12ED, 12EEDA) MC1 never reads
int32_t InitVfx_5AF50_5B460()
{
	if (!DetectVrDevice_75650())
		return 0;
	if (vrDeviceActive_E12EC)
		vfxTracking_9AD08_9AD08 = 1;
	return 1;
}

int32_t ReadVfx_5B210_5B720()
{
	if (!ShutdownVrDevice_75910())
		return 0;
	if (vfxTracking_9AD08_9AD08)
	{
		vfxTrackerY_12EE9E_12EE8E = vrJoystick_17D6CC[1];
		vfxTrackerX_12EEA0_12EE90 = vrJoystick_17D6CC[2];
	}
	return 1;
}

void SetVfxMouse_5B2B0_5B7C0()
{
	SetMouseMinMaxVert_759B0(); // int 33h 6008h of the VFX1 mouse driver
}
// B7700-B772A (joystickFound_B7700_B76F0 in Mc1Game): set by the calibration 3F820 / 3FB60
uint8_t secondStick_B7701_B76F1 = 0;
int16_t joyX_B7702_B76F2 = 0; // -1..1 digital, -80h..80h analog
int16_t joyY_B7704_B76F4 = 0;
int16_t joyMaxX_B7706_B76F6 = 0; // the dead zone of the counts
int16_t joyMaxY_B7708_B76F8 = 0;
int16_t joyMinX_B770A_B76FA = 0;
int16_t joyMinY_B770C_B76FC = 0;
uint16_t joyScaleMaxX_B770E_B76FE = 0; // 800h / the range of the counts
uint16_t joyScaleMaxY_B7710_B7700 = 0;
int16_t joyScaleMinX_B7712_B7702 = 0;
int16_t joyScaleMinY_B7714_B7704 = 0;
int16_t joy2X_B7716_B7706 = 0; // the second stick
int16_t joy2Y_B7718_B7708 = 0;
int16_t joy2MaxX_B771A_B770A = 0;
int16_t joy2MaxY_B771C_B770C = 0;
int16_t joy2MinX_B771E_B770E = 0;
int16_t joy2MinY_B7720_B7710 = 0;
uint16_t joy2ScaleMaxX_B7722_B7712 = 0;
uint16_t joy2ScaleMaxY_B7724_B7714 = 0;
int16_t joy2ScaleMinX_B7726_B7716 = 0;
int16_t joy2ScaleMinY_B7728_B7718 = 0;
uint8_t joyButtons_B772A_B771A = 0; // the bits 10h-80h of 201h, 0 pressed
// 90B24-90B36: the places of the sprites of the calibration on the sound setup (the record + 4 is the sprite)
static const int16_t joyTopLeftX_90B24_90B24 = 0x18A;
static const int16_t joyTopLeftY_90B26_90B26 = 0xE2;
static const int16_t joyBottomRightX_90B2C_90B2C = 0x18A;
static const int16_t joyBottomRightY_90B2E_90B2E = 0xE0;
static const int16_t joyCentreX_90B34_90B34 = 0x18A;
static const int16_t joyCentreY_90B36_90B36 = 0xE4;

// memset(B7700, 0, 2Bh)
static void ResetJoystickState()
{
	joystickFound_B7700_B76F0 = 0;
	secondStick_B7701_B76F1 = 0;
	joyX_B7702_B76F2 = joyY_B7704_B76F4 = 0;
	joyMaxX_B7706_B76F6 = joyMaxY_B7708_B76F8 = joyMinX_B770A_B76FA = joyMinY_B770C_B76FC = 0;
	joyScaleMaxX_B770E_B76FE = joyScaleMaxY_B7710_B7700 = 0;
	joyScaleMinX_B7712_B7702 = joyScaleMinY_B7714_B7704 = 0;
	joy2X_B7716_B7706 = joy2Y_B7718_B7708 = 0;
	joy2MaxX_B771A_B770A = joy2MaxY_B771C_B770C = joy2MinX_B771E_B770E = joy2MinY_B7720_B7710 = 0;
	joy2ScaleMaxX_B7722_B7712 = joy2ScaleMaxY_B7724_B7714 = 0;
	joy2ScaleMinX_B7726_B7716 = joy2ScaleMinY_B7728_B7718 = 0;
	joyButtons_B772A_B771A = 0;
}

static Type_Mc1Entity* Entities()
{
	return mc1Entities;
}

static Type_Mc1PlayerInput& CurrentInput()
{
	return mc1State_AE400_AE3F0->playerInputs_0x7413_29715[mc1State_AE400_AE3F0->currentPlayer_0x08_8];
}

static int16_t ReadS16(const uint8_t* data)
{
	int16_t value;
	memcpy(&value, data, sizeof(value));
	return value;
}

static int32_t ReadS32(const uint8_t* data)
{
	int32_t value;
	memcpy(&value, data, sizeof(value));
	return value;
}

static bool KeyDown(uint8_t scanCode)
{
	return (*pressedKeys_12EEF0_12EEE0)[scanCode] != 0;
}

// the command is set only into an empty slot or over the same command
static bool CommandFree(uint16_t command)
{
	const Type_Mc1PlayerInput& input = CurrentInput();
	return (int16_t)(int8_t)input.command_0x00_0 == (int16_t)command || !input.command_0x00_0;
}

void SetPlayerCommand_188A0_188A0(uint16_t command, uint8_t param)
{
	Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	Type_Mc1PlayerInput& input = CurrentInput();
	Type_Mc1Player_340B& player = state->players_0x340B_13323[state->currentPlayer_0x08_8];
	switch (command)
	{
	case 0:
	case 1:
	case 2:
	case 26:
		input.command_0x00_0 = (uint8_t)command;
		break;
	case 4:
		if (CommandFree(command))
		{
			input.command_0x00_0 = (uint8_t)command;
			input.param_0x01_1 |= param;
		}
		break;
	case 6:
		if (CommandFree(command))
		{
			input.command_0x00_0 = (uint8_t)command;
			input.buttons_0x05_5 |= param;
		}
		break;
	case 10:
	case 11:
	case 12:
	case 14:
	case 16:
	case 18:
	case 19:
	case 29:
		if (CommandFree(command))
			input.command_0x00_0 = (uint8_t)command;
		break;
	case 15:
	{
		// the rebirth: only a dead wizard in the action 3
		if (!CommandFree(command))
			break;
		const Type_Mc1Entity& wizard = Entities()[player.entityIndex_0x0A_10];
		if (wizard.life_0x0C_12 < 0 && wizard.actionIndex_0x46_70 == 3)
			input.command_0x00_0 = (uint8_t)command;
		break;
	}
	case 27:
		if (CommandFree(command) && (player.levelResult_0x02_2 & 2))
			input.command_0x00_0 = (uint8_t)command;
		break;
	case 28:
		if (CommandFree(command) && (player.levelResult_0x02_2 & 4))
			input.command_0x00_0 = (uint8_t)command;
		break;
	case 17:
		if (CommandFree(command))
		{
			input.param_0x01_1 = param;
			input.command_0x00_0 = (uint8_t)command;
		}
		break;
	case 30:
		// the cheats: with the flag 8000h, or for the player named "chronicle"
		if (!(mc1Settings_AE408_AE3F8->flags_0x00_0 & 0x8000) && memcmp(player.name_0x40A_1034, "chronicle", 9))
			break;
		// fall through
	case 20:
	case 21:
	case 22:
	case 23:
	case 24:
	case 25:
		if (CommandFree(command))
		{
			input.command_0x00_0 = (uint8_t)command;
			input.param_0x01_1 = param;
		}
		break;
	}
}

// port: the SDL stick in flight, sent by port_sdl_joystick as E_JOYSTICK_AXIS (-32767..32767) in place of mouse motion
static int16_t joystickYaw = 0;
static int16_t joystickPitch = 0;

static void Mc1OnJoystickAxis(int16_t yaw, int16_t pitch)
{
	joystickYaw = yaw;
	joystickPitch = pitch;
}

// port: the last used device steers, the mouse has priority (as MC2 ComputeMousePlayerMovement_17060)
static bool JoystickSteers()
{
	static bool registered = false;
	if (!registered && EventDispatcher::I)
	{
		std::function<void(int16_t, int16_t)> callBack = Mc1OnJoystickAxis;
		EventDispatcher::I->RegisterEvent(new Event<int16_t, int16_t>(EventType::E_JOYSTICK_AXIS, callBack));
		registered = true;
	}

	static bool joystickSteers = false;
	static int16_t lastMouseX = mousePos_9AD90_9AD90->x;
	static int16_t lastMouseY = mousePos_9AD90_9AD90->y;
	const bool mouseMoved = mousePos_9AD90_9AD90->x != lastMouseX || mousePos_9AD90_9AD90->y != lastMouseY;
	lastMouseX = mousePos_9AD90_9AD90->x;
	lastMouseY = mousePos_9AD90_9AD90->y;
	if (sdlInputLocked || mouseMoved)
		joystickSteers = false;
	else if (joystickYaw || joystickPitch)
		joystickSteers = true;
	return joystickSteers;
}

// port: disableLRButtonsMenuOpen (config.json, as MC2 PlayerInput): both mouse buttons do not open or close the spells
// mode (the map); not while the recorded input plays (sdlInputLocked), which is the original's
static bool Mc1LRButtonsMenuOpenDisabled()
{
	return disableLRButtonsMenuOpen && !sdlInputLocked;
}

void MouseToMove_169E0_169E0()
{
	if (mc1Settings_AE408_AE3F8->speedIndex_0x96_150)
		return;
	int32_t moveX, moveY;
	if (JoystickSteers())
	{
		// the stick as the offset of the mouse from the centre, a released stick flies level
		moveX = joystickYaw * 0x7F / 0x7FFF;
		moveY = -joystickPitch * 0x7F / 0x7FFF;
	}
	else if (*videoMode_12F02E_12F01E == 1 && !lowResScaledUi) // port: else the centre of the screen (in the UI's coordinates)
	{
		moveX = (mousePos_9AD90_9AD90->x * 0x80 - 0xA000) / 0x140;
		moveY = -(mousePos_9AD90_9AD90->y * 0x80 - 0x6400) / 0xC8;
	}
	else
	{
		const int32_t centreX = UiScreenWidth() / 2;
		const int32_t centreY = UiScreenHeight() / 2;
		moveX = (mousePos_9AD90_9AD90->x * 0x80 - centreX * 0x80) / centreX;
		moveY = -((mousePos_9AD90_9AD90->y * 0x80 - centreY * 0x80) / centreY);
	}
	if (moveX < -0x7F)
		moveX = -0x7F;
	if (moveX > 0x7F)
		moveX = 0x7F;
	if (moveY < -0x7F)
		moveY = -0x7F;
	if (moveY > 0x7F)
		moveY = 0x7F;
	if (!sdlInputLocked)
	{
		if (!invertYAxis)
			moveY = -moveY;
		if (invertXAxis)
			moveX = -moveX;
	}
	CurrentInput().moveX_0x03_3 = (int8_t)moveX;
	CurrentInput().moveY_0x04_4 = (int8_t)moveY;
}

// the message of the current player to itself (shown by 20FB0 for the time)
static void ShowMessage(const char* text, int16_t time, int16_t kind)
{
	Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	Type_Mc1Message& message = state->players_0x340B_13323[state->currentPlayer_0x08_8].messages_0x1C_28[state->currentPlayer_0x08_8];
	message.time_0x40_64 = time;
	message.kind_0x42_66 = kind;
	strcpy(message.text_0x00_0, text);
}

static void ShowText(int index)
{
	ShowMessage((const char*)textPointers_AE238_AE228[index], 0x32, 2);
}

void Mc1ShowMessage(const char* text)
{
	char buffer[0x40];
	snprintf(buffer, sizeof(buffer), "%s", text);
	ShowMessage(buffer, 100, 0);
}

extern bool mc1PauseAfterPlay;

void FunctionKeys_16B00_16B00()
{
	Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	Type_Mc1Settings_AE408_AE3F8* settings = mc1Settings_AE408_AE3F8;
	Type_Mc1Player_340B& player = state->players_0x340B_13323[state->currentPlayer_0x08_8];
	uint8_t& key = *lastKey_12EF70_12EF60;
	if (CurrentInput().command_0x00_0)
		return;
	if (mc1PauseAfterPlay && !(settings->flags_0x00_0 & 0x10))
	{
		mc1PauseAfterPlay = false;
		key = 0x19;
	}
	if (KeyDown(0x38))
	{
		// Alt
		switch (key)
		{
		case 0x3B: // F1-F7
		case 0x3C:
		case 0x3D:
		case 0x3E:
		case 0x3F:
		case 0x40:
		case 0x41:
			SetPlayerCommand_188A0_188A0(0x1E, key - 0x3A);
			key = 0;
			break;
		case 0x2F: // V
			if (settings->flags_0x00_0 & 0x8000)
				SetPlayerCommand_188A0_188A0(4, 8);
			key = 0;
			break;
		case 0x1F: // S: save the game (slot C7h)
		case 0x26: // L: load the game
			// port: removed, the level is saved in the pause menu (P, Mc1PauseMenu) as in MC2
			key = 0;
			break;
		}
		return;
	}
	if (KeyDown(0x2A) || KeyDown(0x36))
	{
		// Shift
		switch (key)
		{
		case 0x10: // Q: quit
			SetPlayerCommand_188A0_188A0(2, 0);
			key = 0;
			break;
		case 0x12: // E
			if (settings->flags_0x00_0 & 0x8000)
				SetPlayerCommand_188A0_188A0(0x1A, 0);
			key = 0;
			break;
		case 0x13: // R: restart the level, no castle
			// port: the command 1Ch of the input (its 3C9D0 sets the result 0Ch, as Space after a lost level), so
			// it is recorded; the original sets the result here and the castle (pd + 32h) 0
			if (!(settings->flags_0x00_0 & 0x10))
				CurrentInput().command_0x00_0 = 0x1C;
			key = 0;
			break;
		case 0x21: // F: the level failed
			// port: not with the input recorded (out of the input), else in the level history (Mc1Rewind)
			if ((settings->flags_0x00_0 & 0x8000) && !Mc1InputRecording())
			{
				player.levelResult_0x02_2 |= 4;
				Mc1RewindLocalAction(mc1RewindFail);
			}
			key = 0;
			break;
		case 0x2E: // C: the level completed
			if ((settings->flags_0x00_0 & 0x8000) && !Mc1InputRecording())
			{
				player.levelResult_0x02_2 |= 2;
				Mc1RewindLocalAction(mc1RewindWin);
			}
			key = 0;
			break;
		}
		return;
	}
	if (!(settings->flags_0x00_0 & 0x10) && key == 0x19)
	{
		// P: the pause, the sound and the music stop; port: with the pause menu of MC2 (Mc1PauseMenu)
		Mc1OpenPauseMenu();
		key = 0;
	}
	if (key == 0x13)
	{
		// R
		if (state->options_0x21AD_8621[10] && !state->screenSize_0x219B_8603)
			ToggleResolution_34C80_35040();
		key = 0;
	}
	if (key == 0x39)
	{
		// Space: the rebirth
		SetPlayerCommand_188A0_188A0(0x0F, 0);
		SetPlayerCommand_188A0_188A0(0x1B, 0);
		key = 0;
	}
	switch (key)
	{
	case 0x3B: // F1: the sound
		if (byte_939E4_939E4)
		{
			byte_939E5_939E5 ^= 1;
			ShowText(byte_939E5_939E5 ? 75 : 76);
			StopAllSamples_5D010_5D520();
		}
		break;
	case 0x3C: // F2: the music
		if (!byte_939CC_939CC)
			break;
		if (!byte_939CD_939CD)
		{
			byte_939CD_939CD = 1;
			PlayMusic_5D290_5D7A0((int16_t)state->levelVariant_0x240_576);
			ShowText(77);
		}
		else
		{
			StopMusic_20E60_20E60();
			ShowText(78);
			byte_939CD_939CD = 0;
		}
		break;
	case 0x3D: // F3: the speed (1, 4 or 16 ticks in a frame)
		// port: not with the input recorded (not in the input), else in the level history (Mc1Rewind)
		if ((settings->flags_0x00_0 & 0x10) || Mc1InputRecording())
			break;
		settings->speedIndex_0x96_150 = (uint8_t)((settings->speedIndex_0x96_150 + 1) % 3);
		switch (settings->speedIndex_0x96_150)
		{
		case 0:
			ShowText(63);
			break;
		case 1:
			ShowText(64);
			break;
		case 2:
			ShowText(65);
			break;
		}
		break;
	case 0x3E: // F4: soften
		if (state->options_0x21AD_8621[8])
		{
			state->soften_0x219D_8605 ^= 1;
			ShowText(state->soften_0x219D_8605 ? 41 : 42);
		}
		break;
	case 0x3F: // F5: the reflections
		if (state->options_0x21AD_8621[0])
		{
			state->reflections_0x2195_8597 ^= 1;
			ShowText(state->reflections_0x2195_8597 ? 39 : 40);
		}
		break;
	case 0x40: // F6: the sky
		if (state->options_0x21AD_8621[2] && skyData_AE3D8_AE3C8)
		{
			state->sky_0x2197_8599 ^= 1;
			ShowText(state->sky_0x2197_8599 ? 43 : 44);
		}
		break;
	case 0x41: // F7: the shadows
		if (state->options_0x21AD_8621[1])
		{
			state->shadows_0x2196_8598 ^= 1;
			ShowText(state->shadows_0x2196_8598 ? 37 : 38);
		}
		break;
	case 0x42: // F8: the icons and the map
		state->map_0x2199_8601 ^= 1;
		state->icons_0x219A_8602 ^= 1;
		ShowText(state->map_0x2199_8601 ? 45 : 46);
		break;
	case 0x43: // F9: the speed blur, light, heavy, off
		if (!state->options_0x21AD_8621[7])
			break;
		switch (state->blur_0x219C_8604)
		{
		case 0:
			if (*blurBuffer_AE404_AE3F4)
			{
				state->blur_0x219C_8604++;
				ShowText(49);
			}
			break;
		case 1:
			state->blur_0x219C_8604++;
			ShowText(50);
			break;
		case 2:
			ShowText(51);
			state->blur_0x219C_8604 = 0;
			break;
		}
		break;
	case 0x44: // F10: the screen sizes: red-blue stereo, VFX1, normal
		if (player.mode_0x44A_1098 || !state->options_0x21AD_8621[6])
			break;
		if (Mc1HwVr()) // port: the VR headset has the full view only
			break;
		switch (state->screenSize_0x219B_8603)
		{
		case 0:
			if (*blurBuffer_AE404_AE3F4)
			{
				SetStereoScreen_31600_31640();
				state->screenSize_0x219B_8603 = 1;
				state->setting_0x2198_8600 = 0x28;
			}
			break;
		case 1:
			SetScreenModeAndPalette_315C0_31600();
			state->screenSize_0x219B_8603 = 2;
			break;
		case 2:
			state->screenSize_0x219B_8603 = 0;
			break;
		}
		break;
	case 0x57: // port: F11, the anaglyph (red / cyan glasses) on / off, the hardware renderer only (as MC2)
		if (m_render == "HW")
		{
			anaglyphMode = !anaglyphMode;
			ShowMessage(anaglyphMode ? "Anaglyph On" : "Anaglyph Off", 0x32, 2);
		}
		break;
	default:
		return;
	}
	key = 0;
}

// the game port (201h): the port has none (remc2 leaves out the joystick I/O as well), it reads as with nothing
// connected; a gamepad goes through the SDL layer of remc2 (gamepad_init) as the mouse and the keys
static uint8_t ReadGamePort()
{
	return 0xFF;
}

struct GamePortCounts
{
	uint8_t bits;
	int16_t x, y, x2, y2;
};

// 3F76D: the time of the one-shots of the axes (the second stick with B7701), joystickFound cleared on the timeout
static GamePortCounts ReadGamePortCounts_3F76D_3FAAD()
{
	GamePortCounts counts = {};
	const uint8_t mask = secondStick_B7701_B76F1 ? 0x0F : 3;
	int32_t count = 0x2710;
	while (true)
	{
		counts.bits = ReadGamePort();
		if (!(counts.bits & mask))
			return counts;
		if (counts.bits & 1)
			counts.x++;
		if (counts.bits & 2)
			counts.y++;
		if (counts.bits & 4)
			counts.x2++;
		if (counts.bits & 8)
			counts.y2++;
		if (--count < 0)
			break;
	}
	joystickFound_B7700_B76F0 = 0;
	return counts;
}

// the axis of the analog joystick: -80h..80h out of the calibrated dead zone
static int16_t AnalogAxis(int16_t count, int16_t min, int16_t max, int16_t scaleMin, uint16_t scaleMax)
{
	int32_t value = 0;
	if (count < min)
	{
		value = (int16_t)(count - min) * scaleMin >> 11;
		if (value < -0x80)
			value = -0x80;
	}
	else if (count > max)
	{
		value = (int32_t)((uint32_t)(uint16_t)(count - max) * scaleMax) >> 11;
		if ((uint32_t)value > 0x80)
			value = 0x80;
	}
	return (int16_t)value;
}

void ReadAnalogJoystick_3F587_3F8C7()
{
	if (!joystickFound_B7700_B76F0)
	{
		joyX_B7702_B76F2 = 0;
		joyY_B7704_B76F4 = 0;
		joyButtons_B772A_B771A = 0xFF;
		return;
	}
	const GamePortCounts counts = ReadGamePortCounts_3F76D_3FAAD();
	joyButtons_B772A_B771A = counts.bits & 0xF0;
	if (joystickFound_B7700_B76F0)
	{
		joyX_B7702_B76F2 = AnalogAxis(counts.x, joyMinX_B770A_B76FA, joyMaxX_B7706_B76F6, joyScaleMinX_B7712_B7702, joyScaleMaxX_B770E_B76FE);
		joyY_B7704_B76F4 = AnalogAxis(counts.y, joyMinY_B770C_B76FC, joyMaxY_B7708_B76F8, joyScaleMinY_B7714_B7704, joyScaleMaxY_B7710_B7700);
	}
	if (secondStick_B7701_B76F1)
	{
		joy2X_B7716_B7706 = AnalogAxis(counts.x2, joy2MinX_B771E_B770E, joy2MaxX_B771A_B770A, joy2ScaleMinX_B7726_B7716, joy2ScaleMaxX_B7722_B7712);
		joy2Y_B7718_B7708 = AnalogAxis(counts.y2, joy2MinY_B7720_B7710, joy2MaxY_B771C_B770C, joy2ScaleMinY_B7728_B7718, joy2ScaleMaxY_B7724_B7714);
	}
}

void ReadDigitalJoystick_3F413_3F753()
{
	if (joystickFound_B7700_B76F0)
	{
		int16_t x = 0;
		int16_t y = 0;
		for (int32_t count = 0x2710; count; count--)
		{
			const uint8_t bits = ReadGamePort();
			if (!(bits & 3))
			{
				joyButtons_B772A_B771A = bits;
				joyX_B7702_B76F2 = x < joyMinX_B770A_B76FA ? -1 : x > joyMaxX_B7706_B76F6 ? 1 : 0;
				joyY_B7704_B76F4 = y < joyMinY_B770C_B76FC ? -1 : y > joyMaxY_B7708_B76F8 ? 1 : 0;
				return;
			}
			if (bits & 1)
				x++;
			if (bits & 2)
				y++;
		}
		joystickFound_B7700_B76F0 = 0;
	}
	joyX_B7702_B76F2 = 0;
	joyY_B7704_B76F4 = 0;
	joyButtons_B772A_B771A = 0xFF;
}

// 3F4CE / 3F80E: the axes present (the one-shots end): B7700 the first stick, B7701 the second
static void DetectGamePort_3F4CE_3F80E()
{
	uint8_t bits = 0;
	for (int32_t count = 0x2710; count >= 0; count--)
	{
		bits = ReadGamePort();
		if (!(bits & 0x0F))
			break;
	}
	joystickFound_B7700_B76F0 = (bits & 3) ? 0 : 1;
	secondStick_B7701_B76F1 = (bits & 0x0C) ? 0 : 1;
}

// 3F398 / 3F6D8: the digital stick, the dead zone from half to one and a half of the centre counts
static void CentreDigitalJoystick_3F398_3F6D8()
{
	uint16_t x = 0;
	uint16_t y = 0;
	for (int32_t count = 0x2710; count; count--)
	{
		const uint8_t bits = ReadGamePort();
		if (!(bits & 3))
		{
			joystickFound_B7700_B76F0 = 2;
			joyMinX_B770A_B76FA = (int16_t)(x >> 1);
			joyMaxX_B7706_B76F6 = (int16_t)((x >> 1) + x);
			joyMinY_B770C_B76FC = (int16_t)(y >> 1);
			joyMaxY_B7708_B76F8 = (int16_t)((y >> 1) + y);
			return;
		}
		if (bits & 1)
			x++;
		if (bits & 2)
			y++;
	}
	joystickFound_B7700_B76F0 = 0;
}

// 3F54D / 3F88D: the raw counts of both sticks and the buttons
static void ReadJoystickCounts_3F54D_3F88D()
{
	const GamePortCounts counts = ReadGamePortCounts_3F76D_3FAAD();
	joyButtons_B772A_B771A = counts.bits;
	joyX_B7702_B76F2 = counts.x;
	joyY_B7704_B76F4 = counts.y;
	joy2X_B7716_B7706 = counts.x2;
	joy2Y_B7718_B7708 = counts.y2;
}

// 3FB30 / 3FE70: the sound setup with the sprite until the joystick button 1 is pressed and released
static void WaitJoystickButton_3FB30_3FE70(int16_t x, int16_t y, bitmap_pos_struct_t* sprite)
{
	for (int32_t release = 0; release < 2; release++)
	{
		do
		{
			CopyBackScreen();
			DrawSoundSetup_4B560_4B8A0();
			if (sprite) //!!!!! the original tests (x + y) * 6 + sprite
			{
				if (*videoMode_12F02E_12F01E & 1)
					DrawBitmap320_60CE0_611F0(x, y, *sprite, 1);
				else
					DrawBitmap640_60D18_61228(x, y, *sprite, 1);
			}
			ReadDigitalJoystick_3F413_3F753();
			BlitScreen();
		} while (release ? !(joyButtons_B772A_B771A & 0x10) : (joyButtons_B772A_B771A & 0x10));
		WaitBeam_5CC54_5D164(0);
	}
}

// 3F7D0 / 3FB10: the digital joystick (the gamepad of the sound setup)
void InitDigitalJoystick_3F7D0_3FB10(bitmap_pos_struct_t* sprite)
{
	ResetJoystickState();
	DetectGamePort_3F4CE_3F80E();
	CentreDigitalJoystick_3F398_3F6D8();
	if (!joystickFound_B7700_B76F0)
		return;
	CentreDigitalJoystick_3F398_3F6D8();
	WaitJoystickButton_3FB30_3FE70(joyCentreX_90B34_90B34, joyCentreY_90B36_90B36, sprite);
	inputDevices_90B23_90B23 = 2;
}

// the average of 16 readings of the counts
static void AverageJoystickCounts(int32_t& x, int32_t& y)
{
	int16_t sumX = 0;
	int16_t sumY = 0;
	for (int32_t i = 0; i < 16; i++)
	{
		ReadJoystickCounts_3F54D_3F88D();
		sumX += joyX_B7702_B76F2;
		sumY += joyY_B7704_B76F4;
	}
	x = sumX / 16;
	y = sumY / 16;
}

// 3F820 / 3FB60: the analog joystick, the stick to the top left, the bottom right and the centre with the button;
// the dead zones 3/10 of the way from the centre, the scales 40000h / the rest of the way
void InitAnalogJoystick_3F820_3FB60(bitmap_pos_struct_t* sprite1, bitmap_pos_struct_t* sprite2, bitmap_pos_struct_t* sprite3, uint8_t flags)
{
	DetectGamePort_3F4CE_3F80E();
	CentreDigitalJoystick_3F398_3F6D8();
	if (!joystickFound_B7700_B76F0)
		return;
	joystickFound_B7700_B76F0 = 1;
	int32_t leftX, topY, rightX, bottomY, centreX, centreY;
	WaitJoystickButton_3FB30_3FE70(joyTopLeftX_90B24_90B24, joyTopLeftY_90B26_90B26, sprite1);
	AverageJoystickCounts(leftX, topY);
	WaitJoystickButton_3FB30_3FE70(joyBottomRightX_90B2C_90B2C, joyBottomRightY_90B2E_90B2E, sprite2);
	AverageJoystickCounts(rightX, bottomY);
	WaitJoystickButton_3FB30_3FE70(joyCentreX_90B34_90B34, joyCentreY_90B36_90B36, sprite3);
	AverageJoystickCounts(centreX, centreY);
	uint16_t range = (uint16_t)(rightX - centreX);
	if (range > 0x1E)
	{
		joyMaxX_B7706_B76F6 = (int16_t)(range * 3 / 10 + (uint16_t)centreX);
		joyScaleMaxX_B770E_B76FE = (uint16_t)(0x40000 / ((int32_t)(uint16_t)rightX - joyMaxX_B7706_B76F6));
	}
	else
		joyMaxX_B7706_B76F6 = 0x2710;
	range = (uint16_t)(bottomY - centreY);
	if (range > 0x1E)
	{
		joyMaxY_B7708_B76F8 = (int16_t)(range * 3 / 10 + (uint16_t)centreY);
		joyScaleMaxY_B7710_B7700 = (uint16_t)(0x40000 / ((int32_t)(uint16_t)bottomY - joyMaxY_B7708_B76F8));
	}
	else
		joyMaxY_B7708_B76F8 = 0x2710;
	range = (uint16_t)(centreY - topY);
	if (range > 0x1E)
	{
		joyMinY_B770C_B76FC = (int16_t)((uint16_t)centreY - range * 3 / 10);
		joyScaleMinY_B7714_B7704 = (int16_t)(0x40000 / (joyMinY_B770C_B76FC - (int32_t)(uint16_t)topY));
	}
	else
		joyMinY_B770C_B76FC = 0;
	range = (uint16_t)(centreX - leftX);
	if (range > 0x1E)
	{
		joyMinX_B770A_B76FA = (int16_t)((uint16_t)centreX - range * 3 / 10);
		joyScaleMinX_B7712_B7702 = (int16_t)(0x40000 / (joyMinX_B770A_B76FA - (int32_t)(uint16_t)leftX));
	}
	else
		joyMinX_B770A_B76FA = 0;
	inputDevices_90B23_90B23 = flags;
}

// the joystick buttons 1 and 2 (the bits 10h and 20h, 0 pressed) as the mouse buttons
static void JoystickButtons()
{
	if (!(joyButtons_B772A_B771A & 0x10) && !joyLeftDown_90B21_90B21)
	{
		joyLeftDown_90B21_90B21 = 1;
		*mouseLeftDown_12EFE4_12EFD4 = 1;
		*mouseLeftPressed_12EFDE_12EFCE = 1;
	}
	else if (joyLeftDown_90B21_90B21 && (joyButtons_B772A_B771A & 0x10))
	{
		joyLeftDown_90B21_90B21 = 0;
		*mouseLeftDown_12EFE4_12EFD4 = 0;
		*mouseLeftPressed_12EFDE_12EFCE = 0;
	}
	if (!(joyButtons_B772A_B771A & 0x20) && !joyRightDown_90B22_90B22)
	{
		joyRightDown_90B22_90B22 = 1;
		*mouseRightDown_12EFE2_12EFD2 = 1;
		*mouseRightPressed_12EFDC_12EFCC = 1;
	}
	else if (joyRightDown_90B22_90B22 && (joyButtons_B772A_B771A & 0x20))
	{
		joyRightDown_90B22_90B22 = 0;
		*mouseRightDown_12EFE2_12EFD2 = 0;
		*mouseRightPressed_12EFDC_12EFCC = 0;
	}
}

// the axes as the arrow keys (the joystick without the button 3, or with the VFX1 and the button 3), else 5B2B0
static void JoystickArrows()
{
	const bool button3Up = joyButtons_B772A_B771A & 0x40;
	if (button3Up == (vfxTracking_9AD08_9AD08 != 0))
	{
		if (joyY_B7704_B76F4 < 0)
			(*pressedKeys_12EEF0_12EEE0)[0x48] = 1;
		else if (joyY_B7704_B76F4 > 0)
			(*pressedKeys_12EEF0_12EEE0)[0x50] = 1;
		if (joyX_B7702_B76F2 > 0)
			(*pressedKeys_12EEF0_12EEE0)[0x4D] = 1;
		else if (joyX_B7702_B76F2 < 0)
			(*pressedKeys_12EEF0_12EEE0)[0x4B] = 1;
	}
	else if (vfxTracking_9AD08_9AD08 && !button3Up)
		SetVfxMouse_5B2B0_5B7C0();
}

static void ClearArrows()
{
	(*pressedKeys_12EEF0_12EEE0)[0x48] = 0;
	(*pressedKeys_12EEF0_12EEE0)[0x50] = 0;
	(*pressedKeys_12EEF0_12EEE0)[0x4B] = 0;
	(*pressedKeys_12EEF0_12EEE0)[0x4D] = 0;
}

// the button 4 (bit 80h) is Return every 4 frames
static void JoystickReturn()
{
	Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	if (!(joyButtons_B772A_B771A & 0x80) && !(state->players_0x340B_13323[state->currentPlayer_0x08_8].turn_0x12_18 & 3))
		*lastKey_12EF70_12EF60 = 0x1C;
}

void JoystickInput_3FCA0_3FFE0(int32_t mode, int32_t minX, int32_t minY, int32_t maxX, int32_t maxY, int32_t stepX, int32_t stepY)
{
	if ((uint8_t)mode)
	{
		// a menu: the joystick moves the mouse by the steps in the area, the buttons press
		if (!(inputDevices_90B23_90B23 & 2) && !(inputDevices_90B23_90B23 & 1))
			return;
		JoystickReturn();
		if (*mouseInstalled_9AD98_9AD98)
			ResetMouse_3F370_3F6B0();
		*mouseRightPressed_12EFDC_12EFCC = 0;
		*mouseRightDown_12EFE2_12EFD2 = 0;
		*mouseLeftPressed_12EFDE_12EFCE = 0;
		*mouseLeftDown_12EFE4_12EFD4 = 0;
		if (!joyMenuMouse_90B20_90B20)
		{
			mousePos_9AD90_9AD90->y = 0;
			mousePos_9AD90_9AD90->x = 0;
			joyMenuMouse_90B20_90B20 = 1;
		}
		if (inputDevices_90B23_90B23 & 2)
			ReadDigitalJoystick_3F413_3F753();
		else
			ReadAnalogJoystick_3F587_3F8C7();
		if (joyY_B7704_B76F4 < 0)
			mousePos_9AD90_9AD90->y -= (int16_t)stepY;
		else if (joyY_B7704_B76F4 > 0)
			mousePos_9AD90_9AD90->y += (int16_t)stepY;
		else if (joyX_B7702_B76F2 > 0)
			mousePos_9AD90_9AD90->x += (int16_t)stepX;
		else if (joyX_B7702_B76F2 < 0)
			mousePos_9AD90_9AD90->x -= (int16_t)stepX;
		if (mousePos_9AD90_9AD90->x < (int16_t)minX)
			mousePos_9AD90_9AD90->x = (int16_t)minX;
		else if (mousePos_9AD90_9AD90->x > (int16_t)maxX)
			mousePos_9AD90_9AD90->x = (int16_t)maxX;
		if (mousePos_9AD90_9AD90->y < (int16_t)minY)
			mousePos_9AD90_9AD90->y = (int16_t)minY;
		else if (mousePos_9AD90_9AD90->y > (int16_t)maxY)
			mousePos_9AD90_9AD90->y = (int16_t)maxY;
		if (!(joyButtons_B772A_B771A & 0x10))
		{
			*mouseLeftDown_12EFE4_12EFD4 = 1;
			*mouseLeftPressed_12EFDE_12EFCE = 1;
		}
		if (!(joyButtons_B772A_B771A & 0x20))
		{
			*mouseRightDown_12EFE2_12EFD2 = 1;
			*mouseRightPressed_12EFDC_12EFCC = 1;
		}
		return;
	}

	// the game
	joyMenuMouse_90B20_90B20 = 0;
	if (vfxTracking_9AD08_9AD08)
	{
		// the VFX1 head moves the mouse, the average of the last 2 readings
		if (*mouseInstalled_9AD98_9AD98)
			ResetMouse_3F370_3F6B0();
		ReadVfx_5B210_5B720();
		vfxSamplesY_90B0C_90B0C[vfxIndexY_90B14_90B14] = vfxTrackerY_12EE9E_12EE8E;
		vfxIndexY_90B14_90B14 = (vfxIndexY_90B14_90B14 + 1) % 2;
		const int32_t y = (int16_t)(vfxSamplesY_90B0C_90B0C[0] + vfxSamplesY_90B0C_90B0C[1]) / 2;
		if (*videoMode_12F02E_12F01E & 1)
			mousePos_9AD90_9AD90->y = (int16_t)(y * 400 / 0x31C7 + 0xC8);
		else
			mousePos_9AD90_9AD90->y = (int16_t)(y * 480 / 0x31C7 + 0xF0);
		vfxSamplesX_90B04_90B04[vfxIndexX_90B18_90B18] = vfxTrackerX_12EEA0_12EE90;
		vfxIndexX_90B18_90B18 = (vfxIndexX_90B18_90B18 + 1) % 2;
		const int32_t x = (int16_t)(vfxSamplesX_90B04_90B04[0] + vfxSamplesX_90B04_90B04[1]) / 2;
		mousePos_9AD90_9AD90->x = (int16_t)(x * 640 / 0x31C7 + 0x140);
	}
	if (!(inputDevices_90B23_90B23 & 2) && !(inputDevices_90B23_90B23 & 1) && !(inputDevices_90B23_90B23 & 0x20))
		return;
	if (*mouseInstalled_9AD98_9AD98)
		ResetMouse_3F370_3F6B0();
	if (joystickFound_B7700_B76F0 == 2)
	{
		// digital: the button 3 held moves the mouse smoothly, else the arrows
		ReadDigitalJoystick_3F413_3F753();
		ClearArrows();
		JoystickReturn();
		if ((joyButtons_B772A_B771A & 0x40) && !vfxTracking_9AD08_9AD08)
		{
			joyMouseX_90B1C_90B1C = (int16_t)((int16_t)(joyMouseX_90B1C_90B1C + joyX_B7702_B76F2 * 32) * 28 / 32);
			joyMouseY_90B1E_90B1E = (int16_t)((int16_t)(joyMouseY_90B1E_90B1E + joyY_B7704_B76F4 * 16) * 31 / 32);
			mousePos_9AD90_9AD90->x = (int16_t)(joyMouseX_90B1C_90B1C * 2 + 0x140);
			mousePos_9AD90_9AD90->y = (int16_t)(joyMouseY_90B1E_90B1E * 2 + ((*videoMode_12F02E_12F01E & 1) ? 0xC8 : 0xF0));
		}
		else
			JoystickArrows();
		JoystickButtons();
	}
	else if (joystickFound_B7700_B76F0 == 1)
	{
		// analog: the stick is the mouse, or the arrows
		ReadAnalogJoystick_3F587_3F8C7();
		if ((inputDevices_90B23_90B23 & 0x20) || vfxTracking_9AD08_9AD08)
			ClearArrows();
		JoystickReturn();
		if ((joyButtons_B772A_B771A & 0x40) && !vfxTracking_9AD08_9AD08)
		{
			joyMouseX_90B1C_90B1C = (int16_t)(joyX_B7702_B76F2 * 2);
			joyMouseY_90B1E_90B1E = (int16_t)(joyY_B7704_B76F4 * 2);
			mousePos_9AD90_9AD90->x = (int16_t)(joyMouseX_90B1C_90B1C + 0x140);
			mousePos_9AD90_9AD90->y = (int16_t)(joyMouseY_90B1E_90B1E + ((*videoMode_12F02E_12F01E & 1) ? 0xC8 : 0xF0));
		}
		else
			JoystickArrows();
		JoystickButtons();
	}
}

// a mouse button casts the spell of its side: a click, or held for a spell that repeats (word_0x30) or charges
static void CastSpell(Type_Mc1Entity* wizard, uint16_t slotOffset, int16_t* pressed, const int16_t* down, uint8_t button)
{
	const uint8_t* playerData = wizard->playerData_0xA0_160;
	const int16_t slot = ReadS16(playerData + slotOffset);
	if (slot == -1)
	{
		*pressed = 0;
		return;
	}
	const int32_t index = ReadS32(playerData + 0x214 + slot * 4);
	//!!!!! the original reads the entity -1 (a spell slot without its entity) at state + 7463h - A4h: the end of the
	// player 7 and the inputs of the players, the DOS layout
	Type_Mc1Entity before = {};
	if (index == -1)
		memcpy(&before.rand_0x04_4, (const uint8_t*)mc1State_AE400_AE3F0 + 0x7463 - 0xA4 + 4, 0x98);
	const Type_Mc1Entity& spell = index == -1 ? before : Entities()[index];
	if (spell.byte_0x3C_60 == 1)
	{
		if (*pressed)
		{
			SetPlayerCommand_188A0_188A0(6, button);
			*pressed = 0;
		}
		return;
	}
	if (*pressed || (*down && spell.word_0x30_48 > 0) || (*down && spell.byte_0x3E_62 && (int8_t)spell.byte_0x3D_61 > 0))
	{
		SetPlayerCommand_188A0_188A0(6, button);
		*pressed = 0;
	}
}

static bool spellMenuOpen = false;
static bool spellMenuWaitRelease = false; // a spell was chosen with Ctrl still held
static int16_t spellMenuMouseX = 0;       // the mouse as the menu opened: the flight steers by it, it goes back there
static int16_t spellMenuMouseY = 0;

bool Mc1SpellMenuShown()
{
	return spellMenuOpen;
}

static bool SpellMenuAllowed(Type_Mc1Entity* wizard)
{
	return mc1SpellMenu && !sdlInputLocked && wizard->life_0x0C_12 >= 0 && !(mc1Settings_AE408_AE3F8->flags_0x00_0 & 0x200);
}

// the index (spellOrder_99B88) of the spell of the left button (playerData + 3ACh, a slot of + 214h), -1 for none
static int32_t LeftButtonSpell(Type_Mc1Entity* wizard)
{
	const uint8_t* playerData = wizard->playerData_0xA0_160;
	const int16_t slot = ReadS16(playerData + 0x3AC);
	if (slot < 0 || slot >= 24)
		return -1;
	const int32_t entity = ReadS32(playerData + 0x214 + slot * 4);
	for (int32_t index = 0; index < 24; index++)
		if (entity && ReadS16(playerData + 0x2A4 + spellOrder_99B88_99B88[index] * 2) == entity)
			return index;
	return -1;
}

// the slot (playerData + 214h) of the spell of the index, -1 if the wizard has none
static int8_t SpellSlot(Type_Mc1Entity* wizard, int32_t index)
{
	const uint8_t* playerData = wizard->playerData_0xA0_160;
	const int16_t entity = ReadS16(playerData + 0x2A4 + spellOrder_99B88_99B88[index] * 2);
	for (int32_t slot = 0; slot < 24 && entity > 0; slot++)
		if (ReadS32(playerData + 0x214 + slot * 4) == entity)
			return (int8_t)slot;
	return -1;
}

static void OpenSpellMenu(Type_Mc1Entity* wizard)
{
	spellMenuOpen = true;
	Mc1UpdateScene();
	joystickYaw = 0;
	joystickPitch = 0;
	QueueSound_55370_558A0(0, ReadS16(wizard->playerData_0xA0_160 + 0x30), 0x0E);
	spellMenuMouseX = mousePos_9AD90_9AD90->x;
	spellMenuMouseY = mousePos_9AD90_9AD90->y;
	// the pointer of the spells mode (SetPlayerMode_3DC90 mode 2): the flight's (the first of pointers.tab) is not drawn
	SetCursor_5C05C_5C56C(pointersIndex[1]);
	// the cursor to the middle of the spell of the left button, or of the first spell (as MC2 MoveCursorToSelectedSpell_6D200)
	const int32_t spell = LeftButtonSpell(wizard);
	int32_t x, y, width, height;
	Mc1SpellMenuCell(spell >= 0 ? spell : 0, Mc1UiScale(), &x, &y, &width, &height);
	SetMousePosition_59750_59C60((int16_t)(x + width / 2), (int16_t)(y + height / 2));
}

// closed, the cursor back where it was (restore false: left where it is, a mode of the game moves it)
void Mc1CloseSpellMenu(bool restore)
{
	if (!spellMenuOpen)
		return;
	spellMenuOpen = false;
	Mc1UpdateScene();
	if (restore)
	{
		// back to the flight: its pointer (not drawn) and the mouse as it was (a mode of the game sets its own)
		SetCursor_5C05C_5C56C(pointersIndex[0]);
		SetMousePosition_59750_59C60(spellMenuMouseX, spellMenuMouseY);
	}
}

// Ctrl held: the menu open, a click on a spell puts it on its button
static void SpellMenuInput(Type_Mc1Entity* wizard)
{
	if (spellMenuWaitRelease)
		return;
	if (!spellMenuOpen)
	{
		OpenSpellMenu(wizard);
		*mouseLeftPressed_12EFDE_12EFCE = 0;
		*mouseRightPressed_12EFDC_12EFCC = 0;
		return;
	}
	const bool left = *mouseLeftPressed_12EFDE_12EFCE != 0;
	const bool right = *mouseRightPressed_12EFDC_12EFCC != 0;
	*mouseLeftPressed_12EFDE_12EFCE = 0;
	*mouseRightPressed_12EFDC_12EFCC = 0;
	if (!left && !right)
		return;
	const int32_t spell = Mc1SpellMenuCellAt(mousePos_9AD90_9AD90->x, mousePos_9AD90_9AD90->y, Mc1UiScale());
	if (!Mc1SpellMenuUsable(wizard, spell))
		return;
	const int8_t slot = SpellSlot(wizard, spell);
	if (slot < 0)
		return;
	// the left button when both are pressed, as the spells mode (ProcessSpellsInput)
	SetPlayerCommand_188A0_188A0(left ? 0x15 : 0x16, slot);
	Mc1CloseSpellMenu(true);
	spellMenuWaitRelease = true;
}

// the flight steers by the mouse as the menu opened, not by the cursor over the menu
static void SpellMenuMouseToMove()
{
	const int16_t x = mousePos_9AD90_9AD90->x;
	const int16_t y = mousePos_9AD90_9AD90->y;
	mousePos_9AD90_9AD90->x = spellMenuMouseX;
	mousePos_9AD90_9AD90->y = spellMenuMouseY;
	MouseToMove_169E0_169E0();
	mousePos_9AD90_9AD90->x = x;
	mousePos_9AD90_9AD90->y = y;
}

// 17C79: the keys with Ctrl (1-0), Alt or Shift, then the plain keys, the arrows and the mouse
static void ProcessGameInput(Type_Mc1State_AE400_AE3F0* state, Type_Mc1Player_340B& player)
{
	Type_Mc1Settings_AE408_AE3F8* settings = mc1Settings_AE408_AE3F8;
	if (CurrentInput().command_0x00_0)
	{
		*mouseLeftPressed_12EFDE_12EFCE = 0;
		*mouseRightPressed_12EFDC_12EFCC = 0;
		return;
	}
	if (Mc1TakeAbandon())
	{
		// port: the OK of the dialog of Esc, the commands of Esc
		SetPlayerCommand_188A0_188A0(0x1B, 0);
		SetPlayerCommand_188A0_188A0(0x1D, 0);
		return;
	}
	FunctionKeys_16B00_16B00();
	JoystickInput_3FCA0_3FFE0(0, 0x100, 0xA0, 0x280, 0x190, 0x10, 8);
	Type_Mc1Entity* wizard = &Entities()[player.entityIndex_0x0A_10];
	CurrentInput().buttons_0x05_5 = 0;
	uint8_t& key = *lastKey_12EF70_12EF60;
	if (KeyDown(0x1D))
	{
		// Ctrl 1-0
		if (key >= 2 && key <= 0x0B)
		{
			SetPlayerCommand_188A0_188A0(0x19, key - 2);
			key = 0;
		}
		// port: the spell menu (mc1SpellMenu), in the flight only (mode 4 is a menu over it)
		if (player.mode_0x44A_1098 == 0 && SpellMenuAllowed(wizard))
			SpellMenuInput(wizard);
		else
			Mc1CloseSpellMenu(true);
		if (spellMenuOpen)
			SpellMenuMouseToMove();
		else
			MouseToMove_169E0_169E0();
		return;
	}
	// port: Ctrl let go, the spell menu closes and the cursor goes back
	Mc1CloseSpellMenu(true);
	spellMenuWaitRelease = false;
	if (KeyDown(0x38))
	{
		// Alt
		switch (key)
		{
		case 0x23: // H: VFX1
			if (!Mc1HwVr()) // port: not with the VR headset
				state->vfx_0x219E_8606 ^= 1;
			key = 0;
			break;
		case 0x13: // R
			SetPlayerCommand_188A0_188A0(0x0C, 0);
			key = 0;
			break;
		case 0x1F: // S
			SetPlayerCommand_188A0_188A0(0x0A, 0);
			key = 0;
			break;
		case 0x2F: // V
			SetPlayerCommand_188A0_188A0(4, 8);
			key = 0;
			break;
		case 0x32: // M
			SetPlayerCommand_188A0_188A0(4, 0x10);
			key = 0;
			break;
		case 0x21: // F
			SetPlayerCommand_188A0_188A0(4, 0x20);
			key = 0;
			break;
		case 0x3B: // F1-F7
		case 0x3C:
		case 0x3D:
		case 0x3E:
		case 0x3F:
		case 0x40:
		case 0x41:
			SetPlayerCommand_188A0_188A0(0x1E, key - 0x3A);
			key = 0;
			break;
		}
		MouseToMove_169E0_169E0();
		return;
	}
	if (KeyDown(0x2A) || KeyDown(0x36))
	{
		// Shift
		switch (key)
		{
		case 0x25: // K: the wizard dies
			// port: not with the input recorded (not in the input), else in the level history (Mc1Rewind)
			if (!(settings->flags_0x00_0 & 0x10) && !Mc1InputRecording())
			{
				wizard->life_0x0C_12 = -1;
				Mc1RewindLocalAction(mc1RewindKill);
			}
			key = 0;
			break;
		case 0x26: // L
			SetPlayerCommand_188A0_188A0(6, 0x30);
			key = 0;
			break;
		case 0x2E: // C
			if (settings->flags_0x00_0 & 0x8000)
				SetPlayerCommand_188A0_188A0(0x1B, 0);
			key = 0;
			break;
		case 0x10: // Q: quit
			SetPlayerCommand_188A0_188A0(2, 0);
			key = 0;
			break;
		case 0x12: // E
			if (settings->flags_0x00_0 & 0x8000)
				SetPlayerCommand_188A0_188A0(0x1A, 0);
			key = 0;
			break;
		}
		MouseToMove_169E0_169E0();
		return;
	}
	if (key == 0x1A)
	{
		// [ ]: the size of the view port
		if (!state->screenSize_0x219B_8603 && (int8_t)state->setting_0x2198_8600 < 0x28)
			state->setting_0x2198_8600++;
		key = 0;
	}
	if (key == 0x1B)
	{
		if (!state->screenSize_0x219B_8603 && (int8_t)state->setting_0x2198_8600 > 0x11)
			state->setting_0x2198_8600--;
		key = 0;
	}
	if (key == 0x17)
	{
		// I
		SetPlayerCommand_188A0_188A0(0x10, 0);
		key = 0;
		return;
	}
	if (key == 1)
	{
		// Esc; port: as in MC2 the dialog "Abandon level?" first (Mc1PauseMenu, its OK below), not in the network
		// and after the level is completed
		if (!(settings->flags_0x00_0 & 0x10) && !(player.levelResult_0x02_2 & 2))
			Mc1OpenAbandonDialog();
		else
		{
			SetPlayerCommand_188A0_188A0(0x1B, 0);
			SetPlayerCommand_188A0_188A0(0x1D, 0);
		}
		key = 0;
		return;
	}
	if (key == 0x13)
	{
		// R
		if (state->options_0x21AD_8621[10])
			ToggleResolution_34C80_35040();
		key = 0;
	}
	if (key == 0x39)
	{
		// Space: the rebirth
		SetPlayerCommand_188A0_188A0(0x0F, 0);
		SetPlayerCommand_188A0_188A0(0x1B, 0);
		SetPlayerCommand_188A0_188A0(0x1C, 0);
		key = 0;
	}
	if (*mouseLeftPressed_12EFDE_12EFCE && *mouseRightPressed_12EFDC_12EFCC)
	{
		if (Mc1LRButtonsMenuOpenDisabled())
		{
			// port: disableLRButtonsMenuOpen (as MC2): both buttons fire, the left one stays pressed (MC2 clears the
			// right one only); Return still opens the spells mode
			*mouseRightPressed_12EFDC_12EFCC = 0;
		}
		else
		{
			// both buttons: the spells mode
			if (!(settings->flags_0x00_0 & 0x200) && wizard->life_0x0C_12 >= 0)
				SetPlayerCommand_188A0_188A0(0x14, 2);
			*mouseRightPressed_12EFDC_12EFCC = 0;
			*mouseLeftPressed_12EFDE_12EFCE = 0;
		}
	}
	if (key >= 2 && key <= 0x0B)
	{
		// 1-0
		SetPlayerCommand_188A0_188A0(0x18, key - 2);
		key = 0;
	}
	else if (key == 0x1C)
	{
		// Return: the spells mode
		if (wizard->life_0x0C_12 >= 0)
			SetPlayerCommand_188A0_188A0(0x14, 2);
		key = 0;
	}
	// the arrows
	if (KeyDown(0x48))
		SetPlayerCommand_188A0_188A0(6, 1);
	if (KeyDown(0x50))
		SetPlayerCommand_188A0_188A0(6, 2);
	if (KeyDown(0x4B))
		SetPlayerCommand_188A0_188A0(6, 4);
	if (KeyDown(0x4D))
		SetPlayerCommand_188A0_188A0(6, 8);
	CastSpell(wizard, 0x3AC, mouseLeftPressed_12EFDE_12EFCE, mouseLeftDown_12EFE4_12EFD4, 0x10);
	CastSpell(wizard, 0x3B0, mouseRightPressed_12EFDC_12EFCC, mouseRightDown_12EFE2_12EFD2, 0x20);
	MouseToMove_169E0_169E0();
}

// 18457: the spell under the mouse to a key 1-0 (17h), to the left (15h) or the right (16h) button
static void ProcessSpellsInput(Type_Mc1State_AE400_AE3F0* state, Type_Mc1Player_340B& player)
{
	Type_Mc1Settings_AE408_AE3F8* settings = mc1Settings_AE408_AE3F8;
	const uint8_t width = spritesIndex[3].width_4;
	const uint8_t height = spritesIndex[3].height_5;
	JoystickInput_3FCA0_3FFE0(1, (int16_t)(0x280 - width * 4), 0xA2, (int16_t)(0x280 - width), (int16_t)(0xA2 + height * 5), width, height);
	FunctionKeys_16B00_16B00();
	Type_Mc1Entity* wizard = &Entities()[player.entityIndex_0x0A_10];
	Type_Mc1PlayerInput& input = CurrentInput();
	uint8_t& key = *lastKey_12EF70_12EF60;
	if (wizard->life_0x0C_12 < 0)
		SetPlayerCommand_188A0_188A0(0x14, 0);
	// the slot of the selected spell: its entity (playerData + 2A4h) among the spells of the wizard (+ 214h)
	auto spellSlot = [&](int8_t* slot) {
		const uint8_t* playerData = wizard->playerData_0xA0_160;
		for (int32_t i = 0; i < 24; i++)
		{
			if (ReadS16(playerData + 0x2A4 + spellOrder_99B88_99B88[settings->selectedSpell_0x16_22] * 2) == ReadS32(playerData + 0x214 + i * 4))
			{
				*slot = (int8_t)i;
				return true;
			}
		}
		return false;
	};
	if (key >= 2 && key <= 0x0B)
	{
		if (settings->selectedSpell_0x16_22 != -1)
		{
			input.command_0x00_0 = 0x17;
			input.param_0x01_1 = (int8_t)(key - 2);
			input.param2_0x02_2 = -1;
			spellSlot(&input.param2_0x02_2);
		}
		key = 0;
	}
	// both buttons or Return back to the game; port: Return only with disableLRButtonsMenuOpen (as MC2 case 7)
	if ((*mouseLeftPressed_12EFDE_12EFCE && *mouseRightPressed_12EFDC_12EFCC && !Mc1LRButtonsMenuOpenDisabled()) || key == 0x1C)
	{
		key = 0;
		*mouseRightPressed_12EFDC_12EFCC = 0;
		*mouseLeftPressed_12EFDE_12EFCE = 0;
		SetPlayerCommand_188A0_188A0(0x14, 0);
	}
	else if (*mouseLeftPressed_12EFDE_12EFCE)
	{
		*mouseLeftPressed_12EFDE_12EFCE = 0;
		if (settings->selectedSpell_0x16_22 != -1)
		{
			input.command_0x00_0 = 0x15;
			input.param_0x01_1 = -1;
			spellSlot(&input.param_0x01_1);
		}
	}
	else if (*mouseRightPressed_12EFDC_12EFCC)
	{
		*mouseRightPressed_12EFDC_12EFCC = 0;
		if (settings->selectedSpell_0x16_22 != -1)
		{
			input.command_0x00_0 = 0x16;
			input.param_0x01_1 = -1;
			spellSlot(&input.param_0x01_1);
		}
	}
	key = 0;
}

void ProcessInput_17C20_17C20()
{
	Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	Type_Mc1Player_340B& player = state->players_0x340B_13323[state->currentPlayer_0x08_8];
	uint8_t& key = *lastKey_12EF70_12EF60;
	if (player.computer_0x09_9 == 1)
	{
		// the computer plays (the demo): F1 leaves
		if (KeyDown(0x3B))
			SetPlayerCommand_188A0_188A0(2, 0);
		return;
	}
	// port: the spell menu is of the flight only (the other modes place the cursor themselves)
	if (player.mode_0x44A_1098 != 0 && player.mode_0x44A_1098 != 4)
		Mc1CloseSpellMenu(false);
	switch (player.mode_0x44A_1098)
	{
	case 0:
	case 4:
		ProcessGameInput(state, player);
		break;
	case 1:
		// the help: both buttons or Return back to the game
		FunctionKeys_16B00_16B00();
		if ((*mouseLeftPressed_12EFDE_12EFCE && *mouseRightPressed_12EFDC_12EFCC) || key == 0x1C)
		{
			key = 0;
			*mouseRightPressed_12EFDC_12EFCC = 0;
			*mouseLeftPressed_12EFDE_12EFCE = 0;
			SetPlayerCommand_188A0_188A0(0x14, 0);
		}
		break;
	case 2:
		ProcessSpellsInput(state, player);
		break;
	case 3:
		// a message being typed: Return sends it, letters, digits, backspace and space are added
		if (key && key <= 0x7F)
		{
			const uint8_t c = scanCodeChars_9AD0C_9AD0C[key];
			if (key == 0x1C)
				SetPlayerCommand_188A0_188A0(0x13, 0);
			else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == 8 || c == ' ')
				SetPlayerCommand_188A0_188A0(0x11, c);
		}
		key = 0;
		break;
	}
}
