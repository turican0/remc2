#include "Mc1Movie.h"
#include "../../remc2/portability/port_outputs.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>

#include "Mc1Files.h"
#include "Mc1Language.h"
#include "Mc1Game.h"
#include "Mc1Graphics.h"
#include "Mc1Menu.h"
#include "Mc1MenuText.h"
#include "Mc1Shared.h"
#include "Mc1Sound.h"
#include "Mc1System.h"

Type_Mc1FrameHeader frameHeader_AC1A0_AC190 = {};
int32_t frameOffset_AC1B0_AC1A0 = 0;
char frameInfo_AC1B8_AC1A8[256];
void (*frameCallback_AC5C4_AC5B4)() = nullptr;
int16_t musicLoop_AC5DA_AC5CA = 0;
int16_t skipOnInput_90026_90026 = 0;
int32_t framePeriod_9ADC4_9ADC4 = 0;
char moviePath_9ADC8_9ADC8[80];
int16_t savedMouseX_B7314_B7304 = 0;
int16_t savedMouseY_B7316_B7306 = 0;
int16_t savedKey_B7318_B7308 = 0;
int32_t inputChanged_AE410_AE400 = 0;

uint8_t subtitlesLoaded_9009E_9009E = 0;
const char* subtitleText_900A0_900A0 = nullptr;
Type_Mc1Font_96884 subtitleFont_AE460_AE450 = {};
uint8_t* subtitleFontTab_B3288_B3278 = nullptr;
uint8_t* subtitleFontTabEnd_B328C_B327C = nullptr;
uint8_t* subtitleFontData_B3290_B3280 = nullptr;
uint8_t* subtitleArea_B3294_B3284 = nullptr;
uint16_t subtitleAreaSize_B329C_B328C = 0;
static bitmap_pos_struct_t* subtitleFontIndex = nullptr; // port: the index of sfont1.tab with real pointers

Type_Mc1FileEntry subtitleFiles_20EF0_20EF0[3] = {
	{ { "data/screens/sfont1.dat", "data/screens/sfont1.dat" }, &subtitleFontData_B3290_B3280, nullptr, 0, 0 },
	{ { "data/screens/sfont1.tab", "data/screens/sfont1.tab" }, &subtitleFontTab_B3288_B3278, &subtitleFontTabEnd_B328C_B327C, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

// 4A1E4 / 4A524; the fourth record never matches (frame 0), its last bytes are the start of the next table
const Type_Mc1MovieEvent intelEvents_4A1E4_4A524[4] = {
	{ 0, 'A', 10, 0 },
	{ 0, 'E', 5, 0 },
	{ 1, 'S', 1, 0 },
	{ 0, 1, 0, 0x054F },
};

// 4A620 / 4A960; the fourth record never matches, its last bytes are the start of the table at 4A638
const Type_Mc1MovieEvent logoEvents_4A620_4A960[4] = {
	{ 0, 'A', 10, 0 },
	{ 0, 'E', 11, 0 },
	{ 1, 'S', 1, 0 },
	{ 0, 0x18, 0, 0x0841 },
};

// 4A1FC / 4A53C; the last record never matches (its frame is lower)
const Type_Mc1MovieEvent introEvents_4A1FC_4A53C[126] = {
	{ 0, 'O', 5, 0x0 },
	{ 0, 'E', 1, 0x0 },
	{ 0, 'B', 1, 0x0 },
	{ 1, 'M', 1, 0x0 },
	{ 1, 'A', 300, 0x0 },
	{ 4, 'A', 10, 0x0 },
	{ 20, 'S', 1, 0x0 },
	{ 20, 'Q', 0, 0x0 },
	{ 54, 'A', 400, 0x0 },
	{ 55, 'A', 20, 0x0 },
	{ 56, 'S', 2, 0x0 },
	{ 56, 'Q', 1, 0x0 },
	{ 65, 'A', 90, 0x0 },
	{ 66, 'Q', 2, 0x0 },
	{ 66, 'A', 400, 0x0 },
	{ 68, 'A', 20, 0x0 },
	{ 76, 'S', 3, 0x0 },
	{ 76, 'Q', 3, 0x0 },
	{ 80, 'A', 600, 0x0 },
	{ 81, 'A', 20, 0x0 },
	{ 84, 'Q', 4, 0x0 },
	{ 84, 'S', 4, 0x0 },
	{ 93, 'A', 700, 0x0 },
	{ 94, 'A', 20, 0x0 },
	{ 98, 'S', 5, 0x0 },
	{ 98, 'Q', 5, 0x0 },
	{ 106, 'A', 200, 0x0 },
	{ 107, 'A', 20, 0x0 },
	{ 110, 'Q', 6, 0x0 },
	{ 118, 'A', 150, 0x0 },
	{ 119, 'E', 2, 0x0 },
	{ 120, 'A', 20, 0x0 },
	{ 129, 'S', 1, 0x0 },
	{ 129, 'Q', 7, 0x0 },
	{ 132, 'A', 400, 0x0 },
	{ 133, 'A', 20, 0x0 },
	{ 136, 'Q', 8, 0x0 },
	{ 145, 'A', 500, 0x0 },
	{ 146, 'A', 20, 0x0 },
	{ 152, 'S', 2, 0x0 },
	{ 152, 'Q', 9, 0x0 },
	{ 156, 'A', 250, 0x0 },
	{ 157, 'Q', 10, 0x0 },
	{ 159, 'A', 20, 0x0 },
	{ 165, 'S', 3, 0x0 },
	{ 165, 'Q', 11, 0x0 },
	{ 169, 'A', 300, 0x0 },
	{ 170, 'Q', 12, 0x0 },
	{ 172, 'A', 20, 0x0 },
	{ 179, 'S', 4, 0x0 },
	{ 179, 'Q', 13, 0x0 },
	{ 184, 'A', 500, 0x0 },
	{ 185, 'A', 20, 0x0 },
	{ 188, 'S', 5, 0x0 },
	{ 188, 'Q', 14, 0x0 },
	{ 197, 'A', 200, 0x0 },
	{ 198, 'A', 20, 0x0 },
	{ 210, 'A', 100, 0x0 },
	{ 211, 'A', 20, 0x0 },
	{ 211, 'Q', 15, 0x0 },
	{ 212, 'S', 6, 0x0 },
	{ 221, 'A', 5, 0x0 },
	{ 290, 'M', 2, 0x0 },
	{ 300, 'A', 5, 0x0 },
	{ 308, 'E', 3, 0x0 },
	{ 318, 'S', 3, 0x0 },
	{ 343, 'R', 2, 0x0 },
	{ 371, 'A', 10, 0x0 },
	{ 371, 'Q', 16, 0x0 },
	{ 372, 'S', 1, 0x0 },
	{ 420, 'A', 2, 0x0 },
	{ 421, 'I', 0, 0x0 },
	{ 425, 'P', 5, 0x0 },
	{ 642, 'T', 2, 0x0 },
	{ 643, 'S', 4, 0x0 },
	{ 685, 'A', 80, 0x0 },
	{ 686, 'A', 2, 0x0 },
	{ 686, 'E', 4, 0x0 },
	{ 950, 'S', 1, 0x0 },
	{ 996, 'Z', 3, 0x0 },
	{ 1059, 'S', 2, 0x0 },
	{ 1080, 'S', 11, 0x0 },
	{ 1214, 'S', 3, 0x0 },
	{ 1234, 'S', 4, 0x0 },
	{ 1318, 'R', 5, 0x0 },
	{ 1534, 'T', 5, 0x0 },
	{ 1534, 'S', 12, 0x0 },
	{ 1545, 'S', 2, 0x0 },
	{ 1655, 'S', 14, 0x0 },
	{ 1667, 'S', 6, 0x0 },
	{ 1720, 'S', 7, 0x0 },
	{ 1800, 'S', 11, 0x0 },
	{ 1893, 'S', 8, 0x0 },
	{ 1950, 'S', 13, 0x0 },
	{ 2027, 'S', 2, 0x0 },
	{ 2062, 'S', 9, 0x0 },
	{ 2087, 'S', 6, 0x0 },
	{ 2125, 'S', 7, 0x0 },
	{ 2180, 'S', 15, 0x0 },
	{ 2234, 'S', 6, 0x0 },
	{ 2282, 'S', 10, 0x0 },
	{ 2310, 'S', 9, 0x0 },
	{ 2372, 'A', 100, 0x0 },
	{ 2373, 'E', 12, 0x0 },
	{ 2374, 'A', 2, 0x0 },
	{ 2374, 'S', 4, 0x0 },
	{ 2395, 'S', 5, 0x0 },
	{ 2484, 'R', 2, 0x0 },
	{ 2537, 'S', 1, 0x0 },
	{ 2594, 'T', 2, 0x0 },
	{ 2594, 'R', 3, 0x0 },
	{ 2674, 'T', 3, 0x0 },
	{ 2697, 'S', 9, 0x0 },
	{ 2725, 'R', 3, 0x0 },
	{ 2792, 'T', 3, 0x0 },
	{ 2796, 'S', 7, 0x0 },
	{ 2818, 'S', 10, 0x0 },
	{ 2822, 'S', 8, 0x0 },
	{ 2831, 'S', 6, 0x0 },
	{ 2844, 'S', 8, 0x0 },
	{ 2844, 'S', 11, 0x0 },
	{ 2925, 'S', 5, 0x0 },
	{ 2930, 'M', 2, 0x0 },
	{ 2943, 'A', 200, 0x0 },
	{ 2944, 'A', 5, 0x0 },
	{ 234, 0x0, 1345, 0x0 },
};

// 4A568 / 4A8A8
const Type_Mc1MovieEvent titleEvents_4A568_4A8A8[16] = {
	{ 0, 'A', 5, 0 }, { 0, 'E', 10, 0 }, { 2, 'S', 1, 0 }, { 12, 'S', 2, 0 }, { 18, 'S', 2, 0 },
	{ 24, 'S', 1, 0 }, { 34, 'S', 2, 0 }, { 40, 'S', 1, 0 }, { 48, 'S', 1, 0 }, { 56, 'S', 2, 0 },
	{ 62, 'S', 1, 0 }, { 80, 'S', 2, 0 }, { 86, 'S', 1, 0 }, { 92, 'S', 1, 0 }, { 100, 'S', 2, 0 },
	{ 0xFFFF, 0, 0, 0 },
};

uint8_t* titleAnimation_12CB64_12CB54 = nullptr;
uint8_t* titleLoop_12CB68_12CB58 = nullptr;
uint8_t* titleFrame_12CB6C_12CB5C = nullptr;
int16_t titleFrameIndex_12CB70_12CB60 = 0;

Type_Mc1FileEntry titleFiles_4A0D4_4A414[2] = {
	{ { "intro/title-02.dat", "intro/title-04.dat" }, &titleAnimation_12CB64_12CB54, nullptr, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

static void WaitForEvents()
{
	// port: the original waits for the timer interrupt, the port lets SDL deliver the input and the timer
	PollSdlEvents();
	std::this_thread::sleep_for(std::chrono::milliseconds(1));
}

void WaitMovieFrame_10300_10300()
{
	if (skipOnInput_90026_90026 && InputChanged_35710_35AD0())
	{
		*movieStop_AC5DC_AC5CC = 1;
		return;
	}
	if (*movieAllowSkip_AC5DE_AC5CE && (*lastKey_12EF70_12EF60 || *mouseLeftPressed_12EFDE_12EFCE || *mouseRightPressed_12EFDC_12EFCC))
	{
		*movieStop_AC5DC_AC5CC = 1;
		return;
	}
	while (timerTicks_AC5D4_AC5C4 < (uint32_t)framePeriod_9ADC4_9ADC4)
	{
		if (skipOnInput_90026_90026 && InputChanged_35710_35AD0())
		{
			*movieStop_AC5DC_AC5CC = 1;
			return;
		}
		if (*movieAllowSkip_AC5DE_AC5CE
			&& (*lastKey_12EF70_12EF60 || *mouseLeftPressed_12EFDE_12EFCE || *mouseRightPressed_12EFDC_12EFCC))
		{
			*movieStop_AC5DC_AC5CC = 1;
			return;
		}
		WaitForEvents();
	}
	timerTicks_AC5D4_AC5C4 = 0;
}

void ReadMovieFrame_103F0_103F0()
{
	frameOffset_AC1B0_AC1A0 = *movieFileOffset_90028_90028;
	DataFileIO::Read(*movieFile_AC5C0_AC5B0, (uint8_t*)&frameHeader_AC1A0_AC190, 16);
	while (frameHeader_AC1A0_AC190.type_4 != 0xF1FA)
		myprintf("ERROR UNKNOWN FRAME TYPE\n"); //!!!!! an endless loop in the original
	while (frameHeader_AC1A0_AC190.size_0 >= 0xFA00)
		myprintf("PAGE SIZE IS > BSCREEN\n"); //!!!!! an endless loop in the original
	DataFileIO::Read(*movieFile_AC5C0_AC5B0, backScreen_AE3FC_AE3EC, frameHeader_AC1A0_AC190.size_0 - 16);
	*movieFileOffset_90028_90028 += frameHeader_AC1A0_AC190.size_0;
}

void DrawMovieFrame_104D0_104D0()
{
	bool paletteChanged = false;
	frameInfo_AC1B8_AC1A8[0] = 0;
	*chunkStream_AC5BC_AC5AC = backScreen_AE3FC_AE3EC;
	if (frameHeader_AC1A0_AC190.type_4 == 0xF100)
	{
		CopyChunk_103C0_103C0(nullptr, frameHeader_AC1A0_AC190.size_0 - 16);
		ReadMovieFrame_103F0_103F0();
		DrawMovieFrame_104D0_104D0();
	}
	else if (frameHeader_AC1A0_AC190.type_4 == 0xF1FA)
	{
		for (uint32_t index = 0; index < frameHeader_AC1A0_AC190.chunks_6; index++)
		{
			uint8_t* chunkStart = *chunkStream_AC5BC_AC5AC;
#pragma pack(push, 1)
			struct {
				uint32_t size;
				uint16_t type;
			} chunk;
#pragma pack(pop)
			CopyChunk_103C0_103C0((uint8_t*)&chunk, 6);
			int32_t pixels = (uint16_t)*movieWidth_AC5D0_AC5C0 * (uint16_t)*movieHeight_AC5D2_AC5C2;
			switch (chunk.type)
			{
			case 4:
				ReadPalette_108C0_108C0();
				strcat(frameInfo_AC1B8_AC1A8, "COLOUR256 ");
				paletteChanged = true;
				break;
			case 7:
				DecodeSs2_10960_10960();
				strcat(frameInfo_AC1B8_AC1A8, "SS2 ");
				break;
			case 11:
				ReadPalette_108C0_108C0();
				strcat(frameInfo_AC1B8_AC1A8, "COLOUR ");
				paletteChanged = true;
				break;
			case 12:
				DecodeLc_10AB0_10AB0();
				strcat(frameInfo_AC1B8_AC1A8, "LC ");
				break;
			case 13:
				memset(*movieScreen_9001C_9001C, 0, pixels);
				strcat(frameInfo_AC1B8_AC1A8, "BLACK ");
				break;
			case 15:
				DecodeBrun_10BD0_10BD0();
				strcat(frameInfo_AC1B8_AC1A8, "BRUN ");
				break;
			case 16:
				CopyChunk_103C0_103C0((uint8_t*)*movieScreen_9001C_9001C, pixels);
				strcat(frameInfo_AC1B8_AC1A8, "COPY ");
				chunk.size = pixels;
				break;
			case 18:
				CopyChunk_103C0_103C0(nullptr, chunk.size - 6);
				strcat(frameInfo_AC1B8_AC1A8, "PSTAMP ");
				break;
			}
			*chunkStream_AC5BC_AC5AC = chunkStart + chunk.size;
		}
	}
	if (frameCallback_AC5C4_AC5B4)
		frameCallback_AC5C4_AC5B4();
	WaitMovieFrame_10300_10300();
	if (paletteChanged)
	{
		WaitBeam_5CC54_5D164(0);
		if (*movieRedrawText_90024_90024)
		{
			PaletteInstall_319A0_319E0(moviePalette_AC2B8_AC2A8);
			SetSubtitleColor_24BF0_24BF0(FindNearestColor_5CC70_5D180((const uint8_t*)moviePalette_AC2B8_AC2A8, 0x3F, 0x3F, 0x3F));
		}
	}
	// port: the frame timing is done above, the blit does not limit the frame rate
	if (*subtitlesShown_90091_90091)
	{
		*workScreen_12EFF4_12EFE4 += 0x1A40;
		Blit320_5CDA0_5D2B0(UINT8_MAX);
		*workScreen_12EFF4_12EFE4 -= 0x1A40;
	}
	else
		Blit320_5CDA0_5D2B0(UINT8_MAX);
}

void PlayMovie_107C0_107C0(int16_t allowSkip, int16_t redrawText, const Type_Mc1MovieEvent* events)
{
	*movieRedrawText_90024_90024 = redrawText;
	*movieEventIndex_90030_90030 = 0;
	musicLoop_AC5DA_AC5CA = 0;
	*movieFrame_AC5E0_AC5D0 = 0;
	*movieScreen_9001C_9001C = (TColor*)*workScreen_12EFF4_12EFE4;
	*movieFile_AC5C0_AC5B0 = DataFileIO::CreateOrOpenFile(Mc1DataFilePath(moviePath_9ADC8_9ADC8).c_str(), 0x200);
	if (!*movieFile_AC5C0_AC5B0)
		return; // port: the original reads through the failed handle
	DataFileIO::Read(*movieFile_AC5C0_AC5B0, (uint8_t*)movieHeader_AC5C8_AC5B8, 12);
	// port: remc2 keeps the header words in separate variables
	*movieFrames_AC5CE_AC5BE = movieHeader_AC5C8_AC5B8->frameCount_6;
	*movieWidth_AC5D0_AC5C0 = movieHeader_AC5C8_AC5B8->height_8;
	*movieHeight_AC5D2_AC5C2 = movieHeader_AC5C8_AC5B8->width_alt_10;
	*mouseRightPressed_12EFDC_12EFCC = 0;
	*mouseLeftPressed_12EFDE_12EFCE = 0;
	*movieFileOffset_90028_90028 += 12;
	*lastKey_12EF70_12EF60 = 0;
	*movieStop_AC5DC_AC5CC = *lastKey_12EF70_12EF60;
	InitInputChange_356E0_35AA0();
	*movieAllowSkip_AC5DE_AC5CE = allowSkip;
	if (!*movieStop_AC5DC_AC5CC)
	{
		while ((int16_t)*movieFrame_AC5E0_AC5D0 < (int32_t)(uint16_t)*movieFrames_AC5CE_AC5BE - 1)
		{
			MovieEvents_111B0_111B0(events);
			ReadMovieFrame_103F0_103F0();
			DrawMovieFrame_104D0_104D0();
			(*movieFrame_AC5E0_AC5D0)++;
			if (*movieStop_AC5DC_AC5CC)
				break;
		}
	}
	DataFileIO::Close(*movieFile_AC5C0_AC5B0);
	*movieFile_AC5C0_AC5B0 = nullptr;
}

void MovieEvents_111B0_111B0(const Type_Mc1MovieEvent* events)
{
	int16_t index = *movieEventIndex_90030_90030;
	for (;; index++)
	{
		const Type_Mc1MovieEvent& event = events[index];
		if (event.frame_0 != *movieFrame_AC5E0_AC5D0)
			break;
		*movieEventIndex_90030_90030 = index;
		int16_t value = event.value_3;
		switch (event.command_2)
		{
		case 'A':
		case 'a':
			framePeriod_9ADC4_9ADC4 = value;
			break;
		case 'B':
		case 'b':
			StopMusic_20E60_20E60();
			LoadMusicBank_5CEF0_5D400((uint16_t)value);
			break;
		case 'E':
		case 'e':
			StopAllSamples_5D010_5D520();
			LoadSoundBank_5D070_5D580((uint8_t)value);
			break;
		case 'L':
		case 'l':
			if (*fileReadBuffer_9AF08_9AF08)
				ReadIntoFileBuffer_5D230_5D740(*soundEventFile_9ADC0_9ADC0, value);
			PlayMusic_5D290_5D7A0(value);
			musicLoop_AC5DA_AC5CA = 0;
			break;
		case 'M':
		case 'm':
			PlayMusic_5D290_5D7A0(value);
			musicLoop_AC5DA_AC5CA = 0;
			break;
		case 'Z':
		case 'z':
			PlayMusic_5D290_5D7A0(value);
			musicLoop_AC5DA_AC5CA = value + 1;
			break;
		case 'O':
			if (*subtitles_90090_90090)
				InitSubtitles_24AB0_24AB0();
			break;
		case 'K':
			ClearSubtitles_24B80_24B80();
			break;
		case 'P':
			FreeSubtitles_24BB0_24BB0();
			break;
		case 'Q':
			ShowSubtitle_24B50_24B50((const char*)textPointers_AE238_AE228[value]);
			break;
		case 'R':
		case 'r':
			if (byte_939E4_939E4)
				PlaySampleLooped_5D460_5D970(0, value, -1);
			break;
		case 'S':
		case 's':
			if (byte_939E4_939E4)
			{
				if (value)
					PlaySample_5D610_5DB20(0, value);
				else
					StopAllSamples_5D010_5D520();
			}
			break;
		case 'T':
		case 't':
			if (byte_939E4_939E4)
			{
				if (value)
					StopSample_5D750_5DC60(0, value);
				else
					StopAllSamples_5D010_5D520();
			}
			break;
		case 'X':
		case 'x':
			StopMusic_20E60_20E60();
			musicLoop_AC5DA_AC5CA = 0;
			break;
		}
	}
	*movieEventIndex_90030_90030 = index;
	if (musicLoop_AC5DA_AC5CA && sosMIDISongDone_5D7F0_5DD00(song_CBFD8_CBFC8))
	{
		// the looped music ended, start it again
		StopMusic_20E60_20E60();
		PlayMusic_5D290_5D7A0(musicLoop_AC5DA_AC5CA - 1);
	}
}

void InitInputChange_356E0_35AA0()
{
	savedMouseX_B7314_B7304 = mousePos_9AD90_9AD90->x;
	savedMouseY_B7316_B7306 = mousePos_9AD90_9AD90->y;
	savedKey_B7318_B7308 = *lastKey_12EF70_12EF60;
	inputChanged_AE410_AE400 = 0;
}

int32_t InputChanged_35710_35AD0()
{
	if (!inputChanged_AE410_AE400)
	{
		if (mousePos_9AD90_9AD90->x != savedMouseX_B7314_B7304 || mousePos_9AD90_9AD90->y != savedMouseY_B7316_B7306
			|| *mouseLeftDown_12EFE4_12EFD4 || *mouseRightDown_12EFE2_12EFD2 || *lastKey_12EF70_12EF60 != savedKey_B7318_B7308)
		{
			savedMouseX_B7314_B7304 = mousePos_9AD90_9AD90->x;
			savedMouseY_B7316_B7306 = mousePos_9AD90_9AD90->y;
			savedKey_B7318_B7308 = *lastKey_12EF70_12EF60;
			inputChanged_AE410_AE400 = 1;
		}
	}
	return inputChanged_AE410_AE400;
}

int32_t CheckQuitKey_4B430_4B770()
{
	// Shift+Q
	int8_t* keys = *pressedKeys_12EEF0_12EEE0;
	if (!keys[0x2A] && !keys[0x36])
		return 0;
	if (*lastKey_12EF70_12EF60 != 0x10)
		return 0;
	menuDone_96880_96880 = 1;
	mc1State_AE400_AE3F0->players_0x340B_13323[mc1State_AE400_AE3F0->currentPlayer_0x08_8].exitGame_0x04_4 = 1;
	return 1;
}

void WaitSeconds_4B480_4B7C0(void (*callback)(), int32_t seconds)
{
	bool done = false;
	uint32_t end = timerTicks_AC5D4_AC5C4 + seconds * 120;
	while (!done)
	{
		if (CheckQuitKey_4B430_4B770())
			done = true;
		if (*mouseLeftPressed_12EFDE_12EFCE || *mouseRightPressed_12EFDC_12EFCC || *mouseMiddlePressed_12EFDA_12EFCA
			|| *lastKey_12EF70_12EF60)
		{
			*lastKey_12EF70_12EF60 = 0;
			*mouseMiddlePressed_12EFDA_12EFCA = 0;
			*mouseRightPressed_12EFDC_12EFCC = 0;
			*mouseLeftPressed_12EFDE_12EFCE = 0;
			done = true;
		}
		if (end < timerTicks_AC5D4_AC5C4)
			done = true;
		if (!done && callback)
			callback();
		if (!done)
			WaitForEvents();
	}
}

static void ClearAndBlitScreen()
{
	if (*videoMode_12F02E_12F01E & 1)
		ClearScreen320_411D7_41517(*workScreen_12EFF4_12EFE4, 320, 200, 0);
	else
		ClearScreen640_411FD_4153D(*workScreen_12EFF4_12EFE4, 640, 480, 0);
	BlitScreen();
}

void PlayIntelIntro_4EFC0_4F300()
{
	DetectCpu_19470_19470();
	if (mc1Settings_AE408_AE3F8->fastCpu_0x08_8)
	{
		if (!inputDevices_90B23_90B23)
			SetCursor_5C05C_5C56C(bitmap_pos_struct_t{});
		FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
		ClearAndBlitScreen();
		sprintf(moviePath_9ADC8_9ADC8, "intro/intel.dat"); // intro\intel.dat
		*mouseMiddlePressed_12EFDA_12EFCA = 0;
		*mouseRightPressed_12EFDC_12EFCC = 0;
		*mouseLeftPressed_12EFDE_12EFCE = 0;
		*lastKey_12EF70_12EF60 = 0;
		skipOnInput_90026_90026 = 0;
		PlayMovie_107C0_107C0(1, 1, intelEvents_4A1E4_4A524);
		WaitSeconds_4B480_4B7C0(nullptr, 1);
		FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
		StopAllSamples_5D010_5D520();
		StopMusic_20E60_20E60();
		ClearAndBlitScreen();
	}
	mainMenuItem_12CBCE_12CBBE = 9;
}

void PlayLogoIntro_4EE70_4F1B0()
{
	if (!inputDevices_90B23_90B23)
		SetCursor_5C05C_5C56C(bitmap_pos_struct_t{});
	FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
	ClearAndBlitScreen();
	sprintf(moviePath_9ADC8_9ADC8, "intro/logo.dat"); // intro\logo.dat
	*mouseMiddlePressed_12EFDA_12EFCA = 0;
	*mouseRightPressed_12EFDC_12EFCC = 0;
	*mouseLeftPressed_12EFDE_12EFCE = 0;
	*lastKey_12EF70_12EF60 = 0;
	skipOnInput_90026_90026 = 0;
	PlayMovie_107C0_107C0(1, 1, logoEvents_4A620_4A960);
	WaitSeconds_4B480_4B7C0(nullptr, 8);
	FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
	StopAllSamples_5D010_5D520();
	StopMusic_20E60_20E60();
	ClearAndBlitScreen();
	mainMenuItem_12CBCE_12CBBE = 0;
}

void PlayMainIntro_4D3B0_4D6F0()
{
	if (!inputDevices_90B23_90B23)
		SetCursor_5C05C_5C56C(bitmap_pos_struct_t{});
	FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
	ClearAndBlitScreen();
	sprintf(moviePath_9ADC8_9ADC8, "intro/intro.dat"); // intro\intro.dat
	*mouseRightPressed_12EFDC_12EFCC = 0;
	*mouseLeftPressed_12EFDE_12EFCE = 0;
	(*pressedKeys_12EEF0_12EEE0)[1] = 0;
	*lastKey_12EF70_12EF60 = 0;
	if (menuFlags_12CBD5_12CBC5 & 2)
	{
		// intro.pld existed, the intro can be skipped
		if (attractFlags_12CBD6_12CBC6 & 1)
			skipOnInput_90026_90026 = 1;
		PlayMovie_107C0_107C0(1, 1, introEvents_4A1FC_4A53C);
		skipOnInput_90026_90026 = 0;
	}
	else
		PlayMovie_107C0_107C0(0, 1, introEvents_4A1FC_4A53C);
	FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
	FreeSubtitles_24BB0_24BB0();
	StopAllSamples_5D010_5D520();
	StopMusic_20E60_20E60();
	ClearAndBlitScreen();
	menuFlags_12CBD5_12CBC5 |= 6;
	if (!(attractFlags_12CBD6_12CBC6 & 1))
		mainMenuItem_12CBCE_12CBBE = 8;
	else
	{
		mainMenuItem_12CBCE_12CBBE = 2;
		attractFlags_12CBD6_12CBC6 &= 0xFE;
	}
	menuFlags_12CBD5_12CBC5 &= 0xFE;
}

void AnimateTitle_4F120_4F460()
{
	uint32_t start = timerTicks_AC5D4_AC5C4;
	titleFrame_12CB6C_12CB5C = (uint8_t*)DecodeAnimationFrame_1002D_1002D((int8_t*)titleFrame_12CB6C_12CB5C,
		(int8_t*)*workScreen_12EFF4_12EFE4);
	titleFrameIndex_12CB70_12CB60++;
	if (titleFrameIndex_12CB70_12CB60 == 5)
	{
		// frames 1-4 loop
		titleFrameIndex_12CB70_12CB60 = 1;
		titleFrame_12CB6C_12CB5C = titleLoop_12CB68_12CB58;
	}
	else if (titleFrameIndex_12CB70_12CB60 == 1 && !titleLoop_12CB68_12CB58)
		titleLoop_12CB68_12CB58 = titleFrame_12CB6C_12CB5C;
	BlitScreen();
	if (*mouseLeftPressed_12EFDE_12EFCE || *mouseRightPressed_12EFDC_12EFCC || *mouseMiddlePressed_12EFDA_12EFCA
		|| *lastKey_12EF70_12EF60)
		return;
	while (start + 16 >= timerTicks_AC5D4_AC5C4)
		WaitForEvents();
}

void TitleScreen_4F1E0_4F520()
{
	if (!inputDevices_90B23_90B23)
		SetCursor_5C05C_5C56C(bitmap_pos_struct_t{});
	FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
	ClearAndBlitScreen();
	// the animated title needs the big textures (enough memory)
	bool animated = mc1State_AE400_AE3F0->tileTextureSize_0x21A0_8608 == 0x20;
	if (animated)
	{
		LoadFileGroup_40440_40780(titleFiles_4A0D4_4A414);
		titleFrame_12CB6C_12CB5C = titleAnimation_12CB64_12CB54;
		titleLoop_12CB68_12CB58 = nullptr;
		titleFrameIndex_12CB70_12CB60 = 0;
	}
	// intro\title-01.dat / intro\title-03.dat
	sprintf(moviePath_9ADC8_9ADC8, "%s", mc1Variant == MC1_VARIANT_HW ? "intro/title-03.dat" : "intro/title-01.dat");
	*mouseMiddlePressed_12EFDA_12EFCA = 0;
	*mouseRightPressed_12EFDC_12EFCC = 0;
	*mouseLeftPressed_12EFDE_12EFCE = 0;
	*lastKey_12EF70_12EF60 = 0;
	if (attractFlags_12CBD6_12CBC6 & 2)
		skipOnInput_90026_90026 = 1;
	PlayMovie_107C0_107C0(1, 1, titleEvents_4A568_4A8A8);
	skipOnInput_90026_90026 = 0;
	if (!*movieStop_AC5DC_AC5CC)
		WaitSeconds_4B480_4B7C0(animated ? AnimateTitle_4F120_4F460 : nullptr, 6);
	dword_12CBB0_12CBA0 = 0;
	FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
	StopAllSamples_5D010_5D520();
	StopMusic_20E60_20E60();
	ClearAndBlitScreen();
	if (animated)
		FreeFileGroup_61610_61B20(titleFiles_4A0D4_4A414);
	mainMenuItem_12CBCE_12CBBE = 2;
	attractFlags_12CBD6_12CBC6 &= 0xFD;
}

void InitSubtitles_24AB0_24AB0()
{
	if (subtitlesLoaded_9009E_9009E)
		return;
	subtitlesLoaded_9009E_9009E = 1;
	*subtitlesShown_90091_90091 = 1;
	LoadFileGroup_40440_40780(subtitleFiles_20EF0_20EF0);
	SetTextWindow_51360_516A0(10, 180, 300, 50);
	// 519E0 relocates sfont1.tab in place (not doubled)
	BuildSpritesIndex(&subtitleFontIndex, subtitleFontTab_B3288_B3278, subtitleFontTabEnd_B328C_B327C,
		subtitleFontData_B3290_B3280, false);
	AddLanguageGlyphs(subtitleFontIndex, subtitleFontTab_B3288_B3278, subtitleFontTabEnd_B328C_B327C, Mc1FontKind::SFont1, false); // port
	InitFont_51480_517C0(&subtitleFont_AE460_AE450, subtitleFontIndex, palette_AE428_AE418);
	subtitleFont_AE460_AE450.color1_0x06_6 = FindNearestColor_5CC70_5D180(palette_AE428_AE418, 0x3F, 0x3F, 0x3F);
	// the rows 180-239 of the work screen
	subtitleAreaSize_B329C_B328C = 0x4B00;
	subtitleArea_B3294_B3284 = *workScreen_12EFF4_12EFE4 + 0xE100;
	ClearSubtitles_24B80_24B80();
}

void ShowSubtitle_24B50_24B50(const char* text)
{
	if (!subtitlesLoaded_9009E_9009E)
		return;
	ClearSubtitles_24B80_24B80();
	DrawText_51560_518A0(&subtitleFont_AE460_AE450, 0, 0, text);
	subtitleText_900A0_900A0 = text;
}

void ClearSubtitles_24B80_24B80()
{
	if (subtitlesLoaded_9009E_9009E)
		memset(subtitleArea_B3294_B3284, 0, subtitleAreaSize_B329C_B328C);
}

void FreeSubtitles_24BB0_24BB0()
{
	if (!subtitlesLoaded_9009E_9009E)
		return;
	ClearSubtitles_24B80_24B80();
	FreeFileGroup_61610_61B20(subtitleFiles_20EF0_20EF0);
	FreeSpritesIndex(&subtitleFontIndex);
	*subtitlesShown_90091_90091 = 0;
	subtitlesLoaded_9009E_9009E = 0;
	subtitleText_900A0_900A0 = nullptr;
}

void SetSubtitleColor_24BF0_24BF0(uint8_t color)
{
	if (!subtitlesLoaded_9009E_9009E)
		return;
	// the palette of the movie changed, the text is drawn again in its white
	subtitleFont_AE460_AE450.color1_0x06_6 = color;
	if (subtitleText_900A0_900A0)
		ShowSubtitle_24B50_24B50(subtitleText_900A0_900A0);
}

// 4A5D8 / 4A918 (levelw1, levelw2), 4A1C0 / 4A500 (levelose), 4A638 / 4A978 (outro); the last record never matches
const Type_Mc1MovieEvent levelWonEvents_4A5D8_4A918[6] = {
	{ 0, 'A', 10, 0 },
	{ 0, 'B', 1, 0 },
	{ 0, 'E', 6, 0 },
	{ 1, 'M', 2, 0 },
	{ 200, 'S', 1, 0 },
	{ 0, 0, 0x0A41, 0 },
};

const Type_Mc1MovieEvent levelLostEvents_4A1C0_4A500[6] = {
	{ 0, 'A', 10, 0 },
	{ 0, 'B', 1, 0 },
	{ 0, 'E', 8, 0 },
	{ 1, 'M', 2, 0 },
	{ 50, 'S', 1, 0 },
	{ 0, 0, 0x0A41, 0 },
};

const Type_Mc1MovieEvent outroEvents_4A638_4A978[8] = {
	{ 0, 'A', 8, 0 },
	{ 0, 'E', 9, 0 },
	{ 0, 'B', 1, 0 },
	{ 1, 'M', 2, 0 },
	{ 30, 'S', 1, 0 },
	{ 43, 'S', 2, 0 },
	{ 130, 'S', 3, 0 },
	{ 0x5300, 1, 0x7754, 0x26 },
};

// 999B8 of both games: the names of the levels by the level index
static const char* const levelNamesMc1_999B8[51] = {
	nullptr, "1. Al Jahan", "2. Khallabad", "3. Sulghir", "4. Akrir", "5. Cessecca", "6. Qazziel", "7. Ar Ulnan",
	"8. Gillah", "9. Kutoor", "10. Rannaxior", "11. Zanzandria", "12. Mehkhel", "13. Dullighir", "14. Nazzajahn",
	"15. Al Saumam", "16. Aflahkstahn", "17. Jan Tabar", "18. Kireemir", "19. Ar Vilim", "20. Jondd Warr",
	"21. Khaghabal", "22. Ul Ramin", "23. Naqual", "24. Quaddimar", "25. Ottommia", "26. Xikhypt", "27. Shebbahn",
	"28. Hazzanjahn", "29. Zakhazaran", "30. Banahstur", "31. Idirya", "32. Thammon", "33. Jahrrid", "34. Khatoud",
	"35. Shai Yulim", "36. Moorrok", "37. Quahahn", "38. Yoggohr", "39. Ar Zaljan", "40. Arrimir", "41. Ooramesa",
	"42. Ghabbaladan", "43. Tekumir", "44. Zantor", "45. Dubbahn", "46. Ephieria", "47. Inixxia", "48. Meebir",
	"49. Shal Kazan", "50. Volcania",
};

static const char* const levelNamesHw_999B8[51] = {
	nullptr, "1. Goyaan", "2. Cyrecius", "3. Esyphium", "4. Barabban", "5. Tervilar", "6. Imnara", "7. Kouppi",
	"8. Fayaoud", "9. Rama'Q", "10. Halaj", "11. Uzurmin", "12. Dhellea", "13. Nimahm", "14. Buhrghrok", "15. Sendel",
	"16. Cassida", "17. Illyum Gar", "18. Haj Vonor", "19. Enzanidor", "20. Adra Geria", "21. Krethe", "22. Wassat",
	"23. An Jafud", "24. Axmuhl", "25. Abnasur", "26. Xikhypt", "27. Shebbahn", "28. Hazzanjahn", "29. Zakhazaran",
	"30. Banahstur", "31. Idirya", "32. Thammon", "33. Jahrrid", "34. Khatoud", "35. Shai Yulim", "36. Moorrok",
	"37. Quahahn", "38. Yoggohr", "39. Ar Zaljan", "40. Arrimir", "41. Ooramesa", "42. Ghabbaladan", "43. Tekumir",
	"44. Zantor", "45. Dubbahn", "46. Ephieria", "47. Inixxia", "48. Meebir", "49. Shal Kazan", "50. Volcania",
};

// the font of the results (96894: the glyphs of sfont2 as sprites) and its files
static uint8_t* resultsFontTab_12CB40_12CB30 = nullptr;
static uint8_t* resultsFontTabEnd_12CB44_12CB34 = nullptr;
static uint8_t* resultsFontData_12CB48_12CB38 = nullptr;
static bitmap_pos_struct_t* resultsFontIndex = nullptr;
static Type_Mc1Font_96884 resultsFont_96894_96884 = { nullptr, 0x10, 0, 0, 0 };

static Type_Mc1FileEntry resultsFontFiles_49FCC_4A30C[3] = {
	{ { "data/screens/sfont2.dat", "data/screens/sfont2.dat" }, &resultsFontData_12CB48_12CB38, nullptr, 0, 0 },
	{ { "data/screens/sfont2.tab", "data/screens/sfont2.tab" }, &resultsFontTab_12CB40_12CB30, &resultsFontTabEnd_12CB44_12CB34, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

static void ResetMenuInput()
{
	*mouseMiddlePressed_12EFDA_12EFCA = 0;
	*mouseRightPressed_12EFDC_12EFCC = 0;
	*mouseLeftPressed_12EFDE_12EFCE = 0;
	*lastKey_12EF70_12EF60 = 0;
}

// a line of the results: the label at 28h, the value right aligned to 258h
static void DrawResultLine(int32_t y, int32_t textIndex, const char* value)
{
	DrawText_51560_518A0(&resultsFont_96894_96884, 0x28, y, (const char*)textPointers_AE238_AE228[textIndex]);
	DrawText_51560_518A0(&resultsFont_96894_96884, (int16_t)(0x258 - TextWidth_51420_51760(&resultsFont_96894_96884, value)), y, value);
}

// 4E5B0 / 4E8F0 (the menu item 5, after a level): the movie of the result, then the statistics of the player line by
// line on pperf (a sound each) until a key, the left button or 528h ticks; then the main menu, the outro after the last
void LevelResults_4E5B0_4E8F0()
{
	Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	Type_Mc1Player_340B& player = state->players_0x340B_13323[state->currentPlayer_0x08_8];
	if (!(player.levelResult_0x02_2 & 8))
	{
		if (!inputDevices_90B23_90B23)
			SetCursor_5C05C_5C56C(bitmap_pos_struct_t{});
		FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
		ClearAndBlitScreen();
		const Type_Mc1MovieEvent* events = nullptr;
		if (player.levelResult_0x02_2 & 2)
		{
			sprintf(moviePath_9ADC8_9ADC8, (timerTicks_AC5D4_AC5C4 & 1) ? "intro/levelw2.dat" : "intro/levelw1.dat");
			events = levelWonEvents_4A5D8_4A918;
		}
		else if (player.levelResult_0x02_2 & 4)
		{
			sprintf(moviePath_9ADC8_9ADC8, "intro/levelose.dat");
			events = levelLostEvents_4A1C0_4A500;
		}
		if (events)
		{
			ResetMenuInput();
			skipOnInput_90026_90026 = 0;
			PlayMovie_107C0_107C0(1, 1, events);
		}
		FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
		StopAllSamples_5D010_5D520();
		StopMusic_20E60_20E60();
		ClearAndBlitScreen();
		LoadSoundBank_5D070_5D580(0x0D);
		LoadMusicBank_5CEF0_5D400(0);
		PlayMusic_5D290_5D7A0(1);
		ResetMenuInput();
		mainMenuItem_12CBCE_12CBBE = 2;
		LoadFileGroup_40440_40780(resultsFontFiles_49FCC_4A30C);
		BuildSpritesIndex(&resultsFontIndex, resultsFontTab_12CB40_12CB30, resultsFontTabEnd_12CB44_12CB34, resultsFontData_12CB48_12CB38, true);
		AddLanguageGlyphs(resultsFontIndex, resultsFontTab_12CB40_12CB30, resultsFontTabEnd_12CB44_12CB34, Mc1FontKind::SFont2,
			*videoMode_12F02E_12F01E & 1); // port
		resultsFont_96894_96884.glyphs_0x00_0 = resultsFontIndex + 1; // the tab + 6
		resultsFont_96894_96884.flags_0x04_4 = 0x10;
		resultsFont_96894_96884.mode_0x05_5 = 0;
		ReadPackedFile_3EEA0_3F1E0("data/screens/pperf.pal", menuPalette_12CB9C_12CB8C);
		ReadPackedFile_3EEA0_3F1E0("data/screens/pperf.dat", backScreen_AE3FC_AE3EC);
		CopyBackScreen();
		BlitScreen();
		FadeInOut_61CC0_621D0((TColor*)menuPalette_12CB9C_12CB8C, 0x20, false, 10);
		SetTextWindow_51360_516A0(0, 0, 0x140, 0xC8);
		inputFlags_12CAE4_12CAD4[0] &= 0xFE;
		(*pressedKeys_12EEF0_12EEE0)[1] = 0;
		Type_Mc1Entity* wizard = &mc1Entities[player.entityIndex_0x0A_10];
		const uint8_t* playerData = wizard->playerData_0xA0_160;
		const uint32_t start = timerTicks_AC5D4_AC5C4;
		const char* const* levelNames = mc1Variant == MC1_VARIANT_HW ? levelNamesHw_999B8 : levelNamesMc1_999B8;
		bool sounds[6] = {};
		bool done = false;
		char text[0x40];
		const auto value = [&](int32_t offset) {
			int32_t number;
			memcpy(&number, playerData + offset, sizeof(number));
			snprintf(text, sizeof(text), "% 3d %%", number);
			return text;
		};
		const auto sound = [&](int32_t line) {
			if (!sounds[line])
			{
				PlaySampleAgain_65F10_66420(0, 3);
				sounds[line] = true;
			}
		};
		while (!done)
		{
			if (*lastKey_12EF70_12EF60 || *mouseLeftPressed_12EFDE_12EFCE || timerTicks_AC5D4_AC5C4 > start + 0x528)
			{
				inputFlags_12CAE4_12CAD4[0] &= 0xB6;
				*lastKey_12EF70_12EF60 = 0;
				*mouseLeftPressed_12EFDE_12EFCE = 0;
				(*pressedKeys_12EEF0_12EEE0)[0x39] = 0;
				(*pressedKeys_12EEF0_12EEE0)[0x1C] = 0;
				(*pressedKeys_12EEF0_12EEE0)[1] = 0;
				done = true; //!!!!! the original frees the font here and draws this frame with it, the port after it
			}
			CopyBackScreen();
			const uint32_t time = timerTicks_AC5D4_AC5C4;
			if (time > start + 0x3C)
			{
				const char* name = mc1Settings_AE408_AE3F8->levelIndex_0x11_17 < 51 ? levelNames[mc1Settings_AE408_AE3F8->levelIndex_0x11_17] : nullptr;
				if (name)
					DrawText_51560_518A0(&resultsFont_96894_96884, 0x28, 8, name);
				sound(0);
				DrawResultLine(0x50, 66, value(0x167));
			}
			if (time > start + 0x78)
			{
				sound(1);
				DrawResultLine(0x78, 67, value(0x16F));
			}
			if (time > start + 0xB4)
			{
				sound(2);
				DrawResultLine(0xA0, 68, value(0x16B));
			}
			if (time > start + 0xF0)
			{
				sound(3);
				DrawResultLine(0xC8, 59, value(0x173));
			}
			if (time > start + 0x12C)
			{
				sound(4);
				DrawResultLine(0xF0, 69, value(0x177));
			}
			if (time > start + 0x168)
			{
				sound(5);
				int32_t ticks;
				memcpy(&ticks, playerData + 0x17B, sizeof(ticks));
				const int32_t seconds = ticks / 120;
				snprintf(text, sizeof(text), "%dh% 02dm %02ds", seconds / 3600, seconds / 60 % 60, seconds % 60);
				DrawResultLine(0x118, 79, text);
			}
			BlitScreen();
		}
		FreeFileGroup_61610_61B20(resultsFontFiles_49FCC_4A30C);
		FreeSpritesIndex(&resultsFontIndex);
		FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
		StopMusic_20E60_20E60();
		StopAllSamples_5D010_5D520();
	}
	// 4EE42 / 4F182: the last level 32h, HW 19h
	mainMenuItem_12CBCE_12CBBE = mc1Settings_AE408_AE3F8->levelIndex_0x11_17 == (mc1Variant == MC1_VARIANT_HW ? 25 : 50) ? 10 : 2;
}

// 4D560 / 4D8A0 (the menu item 10, after the last level): the outro, then the game ends (port: started again to the
// main menu, Mc1Main)
void PlayOutro_4D560_4D8A0()
{
	if (!inputDevices_90B23_90B23)
		SetCursor_5C05C_5C56C(bitmap_pos_struct_t{});
	FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
	ClearAndBlitScreen();
	sprintf(moviePath_9ADC8_9ADC8, "intro/outro.dat");
	*mouseRightPressed_12EFDC_12EFCC = 0;
	*mouseLeftPressed_12EFDE_12EFCE = 0;
	(*pressedKeys_12EEF0_12EEE0)[1] = 0;
	*lastKey_12EF70_12EF60 = 0;
	skipOnInput_90026_90026 = 0;
	PlayMovie_107C0_107C0(0, 1, outroEvents_4A638_4A978);
	FadeInOut_61CC0_621D0(nullptr, 0x10, false, 10);
	StopAllSamples_5D010_5D520();
	StopMusic_20E60_20E60();
	Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	menuDone_96880_96880 = 1;
	state->players_0x340B_13323[state->currentPlayer_0x08_8].exitGame_0x04_4 = 1;
	mc1RestartToMenu = 1; // port
	const uint32_t start = timerTicks_AC5D4_AC5C4;
	while (timerTicks_AC5D4_AC5C4 - start < 0x1E0)
		WaitForEvents();
}
