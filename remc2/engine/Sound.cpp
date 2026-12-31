#include "Sound.h"
#include "Type_DB080_CdTrack.h"

#include "PlayerInput.h"

#include "../utilities/Maths.h"
#include "../portability/awe32/Awe32Mdi.h"
#include <mutex>
#include "EventsFunctions.h"
#include "CommandLineParser.h"
#include "GameUI.h"
#include "Graphics.h"
#include "MenusAndIntros.h"
#include "Network.h"
#include "Player.h"
#include "Events.h"
#include "Level.h"
#include "../utilities/StateMonitor.h"
#include "../utilities/RendererTests.h"
#include "ConvertMapInfo.h"
#include "LevelInit.h"
#include "DatTabIndexes.h"
#include "MouseOnOff.h"
#include "../dlc/DlcGame.h"
#include "../dlc/DlcMap.h"
#include "PrintMessages.h"
#include "ReadAndDecompress.h"
#include "Type_DB080_CdTrack.h"

Type_DB080_CdTrack CdTracks_DB080[28] = {
{0x0001,{{0x0000,0x02EE},{0x0339,0x012C},{0x04B0,0x01C2},{0x06BD,0x01C2},{0x08CA,0x0177},{0x0A8C,0x0177},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0C4E,0x020D}}},
{0x0002,{{0x0000,0x0465},{0x04B0,0x020D},{0x0708,0x0258},{0x09AB,0x012C},{0x0B22,0x020D},{0x0D7A,0x01C2},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0F87,0x0258}}},
{0x0003,{{0x0000,0x0384},{0x03CF,0x02A3},{0x06BD,0x0177},{0x087F,0x01C2},{0x0A8C,0x0177},{0x0C4E,0x012C},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0DC5,0x0177}}},
{0x0004,{{0x0000,0x020D},{0x0258,0x012C},{0x03CF,0x01C2},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x05DC,0x0258}}},
{0x0005,{{0x0000,0x02EE},{0x0339,0x0177},{0x04FB,0x012C},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0672,0x02A3}}},
{0x0006,{{0x0000,0x0384},{0x03CF,0x0177},{0x0591,0x0177},{0x0753,0x020D},{0x09AB,0x01C2},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0BB8,0x0177}}},
{0x0007,{{0x0000,0x0465},{0x04B0,0x0177},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0672,0x020D}}},
{0x0008,{{0x0000,0x0384},{0x03CF,0x01C2},{0x05DC,0x0177},{0x079E,0x012C},{0x0915,0x012C},{0x0A8C,0x0258},{0x0D2F,0x020D},{0x0000,0x0000},{0x0000,0x0000},{0x0F87,0x012C}}},
{0x0009,{{0x0000,0x03CF},{0x041A,0x0177},{0x05DC,0x0096},{0x06BD,0x00E1},{0x07E9,0x020D},{0x0A41,0x020D},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0C99,0x020D}}},
{0x000A,{{0x0000,0x02A3},{0x02EE,0x020D},{0x0546,0x0177},{0x0708,0x0258},{0x09AB,0x020D},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0C03,0x012C}}},
{0x000B,{{0x0000,0x0258},{0x02A3,0x0177},{0x0465,0x020D},{0x06BD,0x0177},{0x087F,0x01C2},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0A8C,0x012C}}},
{0x000C,{{0x0000,0x0546},{0x0591,0x0258},{0x0834,0x01C2},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0A41,0x012C}}},
{0x000D,{{0x0000,0x03CF},{0x041A,0x01C2},{0x0627,0x0177},{0x07E9,0x0177},{0x09AB,0x012C},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0B22,0x01C2}}},
{0x000E,{{0x0000,0x02EE},{0x0339,0x02A3},{0x0627,0x020D},{0x087F,0x01C2},{0x0A8C,0x0177},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0C4E,0x020D}}},
{0x000F,{{0x0000,0x0465},{0x04B0,0x00E1},{0x05DC,0x020D},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0834,0x020D}}},
{0x0010,{{0x0000,0x0339},{0x0384,0x020D},{0x05DC,0x00E1},{0x0708,0x00E1},{0x0834,0x0177},{0x09F6,0x012C},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0B6D,0x0177}}},
{0x0011,{{0x0000,0x0465},{0x04B0,0x0177},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0672,0x012C}}},
{0x0012,{{0x0000,0x05DC},{0x0627,0x01C2},{0x0834,0x012C},{0x09AB,0x01C2},{0x0BB8,0x0177},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0D7A,0x012C}}},
{0x0013,{{0x0000,0x020D},{0x0258,0x012C},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x03CF,0x00E1}}},
{0x0014,{{0x0000,0x0339},{0x0384,0x020D},{0x05DC,0x020D},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0834,0x01C2}}},
{0x0015,{{0x0000,0x0339},{0x0384,0x01C2},{0x0591,0x0177},{0x0753,0x020D},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x09AB,0x0177}}},
{0x0016,{{0x0000,0x0465},{0x04B0,0x00E1},{0x05DC,0x020D},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0834,0x01C2}}},
{0x0017,{{0x0000,0x03CF},{0x041A,0x012C},{0x0591,0x0177},{0x0753,0x020D},{0x09AB,0x012C},{0x0B22,0x012C},{0x0C99,0x01C2},{0x0EA6,0x0177},{0x0000,0x0000},{0x1068,0x012C}}},
{0x0018,{{0x0000,0x0339},{0x0384,0x0177},{0x0546,0x020D},{0x079E,0x012C},{0x0915,0x012C},{0x0A8C,0x012C},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0C03,0x0177}}},
{0x0019,{{0x0000,0x04B0},{0x0000,0x0000},{0x04FB,0x02A3},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x07E9,0x0627}}},
{0x001A,{{0x0000,0x0177},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000}}},
{0x001B,{{0x0000,0x0177},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000},{0x0000,0x0000}}},
{0x001C,{{0x5BD0,0x0107},{0x5BE0,0x0107},{0x5BF0,0x0107},{0x5C00,0x0107},{0x5C10,0x0107},{0x5C24,0x0107},{0x5C34,0x0107},{0x5C44,0x0107},{0x5C60,0x0107},{0x5C70,0x0107}}}
};

//int x_DWORD_D4798 = 0; // weak
char soundInitialized_D4B50 = 0; // weak

char soundTimerInstalled_D4B51 = 0; // weak

char FadeVolume_D4B78 = 0; // weak

char fadeMusicVolume_D4B79 = 0; // weak

char IsVolumeFaded_D4B7A = 0; // weak

int TimerIdx_F4940 = -1;

int TimerIdx_180078 = -1;

int TimerIdx_F42A4 = -1;

int TrackOffsets_180084[100]; // fix it -  weak

int cdTrackStarts_180214[101]; // idb

__int16 PlayingTrackIdx_1803E8; // weak

int16_t cdDrive_1803EC; // weak

char cdTrackAudio_1803EE[100]; // idb

int cdLeadOut_180473; // weak

int cdTrackInfo_180486; // weak

char cdTrackFlags_18048A; // weak

uint8_t TrackEndIdx_18049E; // weak

uint8_t TrackStartIdx_1804A1; // weak

//fix str2_E37A4_sound_buffer3 = str_E37A0_sound_buffer2->next_str + v8x[a2].dword_8;
//fix x_DWORD_E380C = str_E3808_music_header->next_str + headerx[drivernumber].dword_8;
//replace str2_E37A4_sound_buffer3 and x_DWORD_E380C with equvivalent index_E37A4_MaxSound and index_E380C_MaxMusic
//tabbuffer rewrite tostruct
//remove index functions


int MaxSoundBufferChannels_E3794 = 10; // weak
bool soundAble_E3798 = true; // weak
bool soundActive_E3799 = true; // weak
bool soundLoaded_E379A = true; // weak
bool autoScanForSoundHardware_E379B = true; // weak
char soundFlag_E379C = 1; // weak
char cdSpeechEnabled_E2A28 = 0; // weak
type_F4FE0 EntitySounds_F4FE0[70];

type_E37A0_sound_buffer2* soundIndex_E37A0 = 0;
//uint8_t* x_DWORD_E37A0_sound_buffer2 = 0; // weak
//replace str2_E37A4_sound_buffer3 and x_DWORD_E380C with equvivalent index_E37A4_MaxSound and index_E380C_MaxMusic
int numOfLoadedSounds_E37A4 = 0;
//int8_t* str2_E37A4_sound_buffer3 = 0; // weak
uint8_t* soundBuffer1_E37A8 = nullptr; // weak
uint8_t defaultSoundIndex_E37AC = 0;
int8_t actualSoundBank_E37AD = -1; // weak
char soundDriverLoaded_E37AE = 0; // weak
int defaultVolume_E37B0 = 127; // weak
__int16 soundFreqType2_E37B4 = 1644; // weak
__int16 SoundNumber_E37B6 = 0; // weak
char soundInitialized_E37B8 = 0; // weak
int soundFrequence_E37BC = 0; // weak
int musicVolume_E37F8 = 127; // weak
bool musicAble_E37FC = true; // weak//2b47fc
bool musicActive_E37FD = true; // weak
bool musicLoaded_E37FE = false; // weak
__int16 songCurrentlyPlaying_E3802 = 0; // weak //2b4802
__int16 m_iNumberOfTracks = 0;
type_E3808_music_header* musicHeader_E3808 = nullptr; // weak
//uint8_t* x_DWORD_E3808_music_header = 0; // weak
//int8_t* x_DWORD_E380C = 0; // weak
int countOfMusicTracks_E380C = 0; // weak
//replace str2_E37A4_sound_buffer3 and x_DWORD_E380C with equvivalent index_E37A4_MaxSound and index_E380C_MaxMusic
uint8_t* musicData_E3810 = nullptr; // weak
//awe32GmIntroMusic: the General MIDI version of the loaded bank, the intro and the cutscenes play it
static type_E3808_music_header* gmMusicHeader = nullptr;
static uint8_t* gmMusicData = nullptr;
static bool songIsGm = false;
uint8_t musicChannel_E3814 = 0; // weak
char awe32Initialized_E3815 = 0; // weak
char warMusicVolume_E3816 = 0; // weak
char warMusicFadeState_E3817 = 1; // weak
char warMusicFading_E3818 = 0; // weak
bool UpdateMusicTimer_E3819 = false; // weak
char warMusicFadeStep_E381A = -1; // weak
__int16 x_WORD_E381C = 0; // weak
__int16 x_WORD_E381E = 0; // weak
__int16 x_WORD_E3820 = 0; // weak
__int16 x_WORD_E3822 = 0; // weak
int x_DWORD_E3824 = 0; // weak
__int16 x_WORD_E3828 = 0; // weak
__int16 x_WORD_E3834 = 0; // weak
int x_DWORD_E383C = 0; // weak
FILE* soundEventFile_E3840 = 0; // weak
int soundEventDelay_E3844 = 5; // weak
//_UNKNOWN unk_E3848; // weak
__int16 x_WORD_E387A = 0; // weak
int fileReadBuffer_E387C = 0; // weak
int x_DWORD_E3880 = 0; // weak
int x_DWORD_E3884 = 0; // weak
int x_DWORD_E3888 = 0; // weak
bool TimerFadeSamples_E388D = false; // weak
//int x_DWORD_E3890 = 0; // weak

int preference_181DAC[19]; // fix it -  weak

char ailDebugStartTime_181C14[256]; // weak

uint8_t x_BYTE_181C2C; // weak

int8_t soundActiveL_E2A14 = 1; // weak
int8_t soundActiveH_E2A14 = 0; // weak

int soundBufferLen_E2A18 = 0; // weak
//int x_DWORD_E2A1C = 0; // weak

HDIGDRIVER hDigSoundEffectsDriver_180B48; // weak
//uint8_t* x_DWORD_180B4C_end_sound_buffer3; // weak
uint32_t SoundBuffer3EndIdx_180B4C;
int16_t MaxLoadedWavIndex_180B50; // weak
AIL_INI musicAILSettings; // weak
char textBuffer_180BE0[512]; // weak
HSEQUENCE m_hMusicSequence_180C78; // weak
HMDIDRIVER hMdiMusicDriver_180C7C; // weak
//int x_DWORD_180C80; // weak
char musicDriverType_180C84; // weak
uint8_t byte_180C90[16];//channels muted by the trigger callback (war music)

HSAMPLE SoundBuffer3_180750[50]; // weak -351750 23 // delka 3fc, tj 2c struktur o delce 17 end x_DWORD_180B4C_end_sound_buffer3
AIL_INI soundEffectsAILSettings; // weak

__int16 midiPort_180B30; // weak

IO_PARMS ioParms_181D90; // weak

__int16 mixerSave_E39A4 = 0; // weak
__int16 mixerSave_E39A6 = 0; // weak
__int16 mixerSave_E39A8 = 0; // weak
__int16 mixerSave_E39AA = 0; // weak
__int16 mixerSave_E39AC = 0; // weak
__int16 mixerSave_E39AE = 0; // weak
__int16 mixerSave_E39B0 = 0; // weak
__int16 mixerSave_E39B2 = 0; // weak
__int16 mixerSave_E39B4 = 0; // weak
__int16 mixerSave_E39B6 = 0; // weak
char midiInitialized_E39B8 = 0; // weak

int ailIndent_181C04 = 0; // weak 352c04
struct tm* ailDebugTime_181C08; // weak
int ailDebugTimer_181C0C; // weak
int ailDebugHundredths_181C10; // weak

uint32_t unk_181B42 = 0; // weak
int16_t CurrentPaletteFade_181B44 = 0; // weak
int x_DWORD_181BE0; // weak
FILE* ailDebufFile_181BF0; // weak
int ailDebugEnabled_181BF4 = 0; // weak//352bf4
int ailDebugAll_181BF8; // weak
int ailDebugHours_181BFC; // weak

__int16 bitBuffer_E3B4C = 0; // weak
char x_BYTE_E3B50 = 0; // weak
char bitCount_E3B51 = 0; // weak

AIL_DRIVER* ailDrivers_181C50[16]; // idb
char textBuffer_181C90[513]; // weak

int mdiTimerBusy_E3E38 = 0; // weak
int savedInterruptFlags_181DA8; // weak

IO_PARMS ioParms_181DF8; // weak
HSAMPLE mainSample_181E10; // weak

int sampleQueueIndex_E3E40 = 0; // weak
bool useSampleData_E3E44 = false; // weak
bool sampleFinished_E3E45 = true; // weak

int awe32PresetsOffset_181E26; // weak
__int16 awe32PresetsSegment_181E2A; // weak
int awe32BankOffset_181E2C; // weak
__int16 awe32BankSegment_181E30; // weak
int unk_181E80x[3]; // weak
int x_DWORD_181E8C; // weak
int x_DWORD_181E90; // weak
int x_DWORD_181E94; // weak
int x_DWORD_181E98; // weak
int x_DWORD_181E9C; // weak
int x_DWORD_181EA0; // weak
int x_DWORD_181EB0; // weak
int x_DWORD_181EB4; // weak
HSEQUENCE x_DWORD_181EB8; // weak
int x_DWORD_181EBC; // weak
int x_DWORD_181EC0; // weak
int x_DWORD_181EC4; // weak
int x_DWORD_181EC8; // weak
int x_DWORD_181ECC; // weak
int x_DWORD_181ED0; // weak
int x_DWORD_181ED4; // weak
int x_DWORD_181ED8; // weak
int x_DWORD_181EDC; // weak
uint8_t unk_181EE0x[512]; // weak
uint8_t* trackerFilterA_182188[6]; // idb
uint8_t* trackerFilterB_1821A0[6]; // idb
uint8_t* trackerFilterC_1821B8[6]; // idb
uint8_t* trackerFilterD_1821D0[6]; // idb
uint8_t* trackerFilterE_1821E8[6]; // idb

int x_DWORD_E4E1C = 0; // weak

type_str_32_16 str_E3E54 = {0, 0}; // weak

int x_DWORD_E3FE2 = 0; // weak
int x_DWORD_E3FE6 = 0; // weak
int timerPeriod_E3FEA = 0; // weak
int ailInBackground_E3FEE = 0; // weak
int ailLockCount_E3FF2 = 0; // weak

int Timers_E3E9C[16];
int TimerPeriods_E3EDC[16]; // weak
int TimerPeriodsMicroSeconds_E3F1C[16]; // weak
int x_DWORD_E3F5C[16]; // weak

int isr_E3FF8 = 0; // weak
int x_DWORD_E3FFC = 0; // weak

int x_DWORD_E3FDC = 0; // weak

int x_DWORD_A1270 = 1397753374; // weak
uint16_t x_WORD_A1277 = 39321; // weak
uint16_t x_WORD_A1286 = 39321; // weak
int x_DWORD_A128C = 2576980377; // weak
uint16_t x_WORD_A12A2 = 39321; // weak
uint16_t x_WORD_A12AC = 39321; // weak
uint16_t x_WORD_A12B3 = 39321; // weak

__int16 bitBuffer2_E3B4E = 0; // weak

int cdDriveReady_E2A6C;
int x_DWORD_17FF10; // weak

uint32_t unk_E4004; // weak
__int16 x_WORD_E4A04 = 0; // weak
int x_DWORD_E4A08 = 0; // weak
uint8_t panTable_E4A0C[128] =//table of sound
{
  0x00,0x02,0x04,0x06,0x08,0x0A,0x0C,0x0E,
  0x10,0x12,0x14,0x16,0x18,0x1A,0x1C,0x1E,
  0x20,0x22,0x24,0x26,0x28,0x2A,0x2C,0x2E,
  0x30,0x32,0x34,0x36,0x38,0x3A,0x3C,0x3E,
  0x40,0x42,0x44,0x46,0x48,0x4A,0x4C,0x4E,
  0x50,0x52,0x54,0x56,0x58,0x5A,0x5C,0x5E,
  0x60,0x62,0x64,0x66,0x68,0x6A,0x6C,0x6E,
  0x70,0x72,0x74,0x76,0x78,0x7A,0x7C,0x80,
  0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,
  0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,
  0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,
  0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,
  0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,
  0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,
  0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,
  0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80
}; // idb
int x_DWORD_E4A8C = 0; // weak
std::string aSamplesPath{ "SAMPLE" }; // weak
int x_DWORD_E4B18 = 0; // weak
char aTimb_0[5] = "TIMB"; // weak
char x_BYTE_E4B2A = -1; // weak
char x_BYTE_E4B2B = -1; // weak
int x_DWORD_E4C90 = 0; // weak
int x_DWORD_E4C94 = 0; // weak

int TimerIdx_180CA0 = -1;
int MusicTimerIdx_180C80 = -1;
int TimerIdx_181C00 = -1;

uint8_t* cdDriveStatus_E2A24 = 0;

int x_DWORD_A9390[128] = {
0x00000008,0x00000011,0x00000012,0x00000013,
0x00000014,0x00000015,0x00000017,0x00000018,
0x0000001A,0x0000001B,0x0000001D,0x0000001E,
0x00000020,0x00000022,0x00000024,0x00000026,
0x00000029,0x0000002B,0x0000002E,0x00000031,
0x00000033,0x00000037,0x0000003A,0x0000003D,
0x00000041,0x00000045,0x00000049,0x0000004D,
0x00000052,0x00000057,0x0000005C,0x00000062,
0x00000067,0x0000006E,0x00000074,0x0000007B,
0x00000082,0x0000008A,0x00000092,0x0000009B,
0x000000A4,0x000000AE,0x000000B9,0x000000C4,
0x000000CF,0x000000DC,0x000000E9,0x000000F7,
0x00000105,0x00000115,0x00000125,0x00000137,
0x00000149,0x0000015D,0x00000172,0x00000188,
0x0000019F,0x000001B8,0x000001D2,0x000001ED,
0x0000020B,0x0000022A,0x0000024B,0x0000026E,
0x00000293,0x000002BA,0x000002E4,0x00000310,
0x0000033E,0x00000370,0x000003A4,0x000003DB,
0x00000416,0x00000454,0x00000496,0x000004DC,
0x00000526,0x00000574,0x000005C8,0x00000620,
0x0000067D,0x000006E0,0x00000748,0x000007B7,
0x0000082D,0x000008A9,0x0000092D,0x000009B8,
0x00000A4C,0x00000AE9,0x00000B90,0x00000C40,
0x00000CFA,0x00000DC0,0x00000E91,0x00000F6F,
0x0000105A,0x00001153,0x0000125B,0x00001371,
0x00001499,0x000015D3,0x00001720,0x00001880,
0x000019F4,0x00001B80,0x00001D23,0x00001EDE,
0x000020B4,0x000022A6,0x000024B6,0x000026E3,
0x00002933,0x00002BA6,0x00002E40,0x00003100,
0x000033E9,0x00003700,0x00003A46,0x00003DBC,
0x00004169,0x0000454C,0x0000496C,0x00004DC6,
0x00005266,0x0000574C,0x00005C80,0x00006200 }; // weak

char hexDigits_D3450[17] = { '0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F',0 }; // weak

const char* envs_E4CC4[7] = { "PATH=Z:\\",
"COMSPEC=Z:\\COMMAND.COM",
"PROMPT=$P$G",
"BLASTER=A220 I7 D1 H5 T6",
"AIL_DEBUG=sound.dbg",//debug
"AIL_SYS_DEBUG=soundd.dbg",//debug
NULL };

char IsTable[256] =
{
  0x00,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x03,0x03,0x03,0x03,0x03,0x01,
  0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,
  0x01,0x0A,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,
  0x0C,0x38,0x38,0x38,0x38,0x38,0x38,0x38,0x38,0x38,0x38,0x0C,0x0C,0x0C,0x0C,0x0C,
  0x0C,0x0C,0x58,0x58,0x58,0x58,0x58,0x58,0x48,0x48,0x48,0x48,0x48,0x48,0x48,0x48,
  0x48,0x48,0x48,0x48,0x48,0x48,0x48,0x48,0x48,0x48,0x48,0x48,0x0C,0x0C,0x0C,0x0C,
  0x0C,0x0C,0x98,0x98,0x98,0x98,0x98,0x98,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,
  0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x88,0x0C,0x0C,0x0C,0x0C,
  0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
}; // weak

int sub_AEF40() { stub_fix_it(); return 0; };
int sub_AEF51() { stub_fix_it(); return 0; };

int(*off_AEB40[2])() = { &sub_AEF40, &sub_AEF51 }; // weak

int32_t AilCallDriver_91F70(AIL_DRIVER* drvr, int32_t fn, VDI_CALL* in, VDI_CALL* out);//AIL_call_driver
void RestoreInterruptFlags_91F50(unsigned int a1);
void AilMdiTimerCallback_9E250(HMDIDRIVER mdidrv) {
	if (!mdiTimerBusy_E3E38)
	{
		mdiTimerBusy_E3E38 = 1;
		savedInterruptFlags_181DA8 = SaveInterruptFlags_91F20();
		AilCallDriver_91F70(mdidrv->drvr_0, 770, nullptr, nullptr);
		RestoreInterruptFlags_91F50(savedInterruptFlags_181DA8);
		mdiTimerBusy_E3E38 = 0;
	}
}; // weak
int sub_A2DE0() { stub_fix_it(); return 0; }; // weak
int sub_A47A0() { stub_fix_it(); return 0; }; // weak
int sub_A4920() { stub_fix_it(); return 0; }; // weak
int sub_A9C00() { stub_fix_it(); return 0; }; // weak
int sub_A9C50() { stub_fix_it(); return 0; }; // weak
void sub_A6F30(void*  /*a*/) { stub_fix_it(); }; // weak

//----- (0008D290) --------------------------------------------------------
void InitSound_8D290()//26e290
{
	MaxSoundBufferChannels_E3794 = maxSimultaniousSounds;

	IO_PARMS ioParms = {}; // [esp+4h] [ebp-3Ch]
	const char* mdSound;
	bool soundCardOk;

	char mdSoundPar1[16]; // [esp+1Ch] [ebp-24h] BYREF

	char soundGamePath[MAX_PATH];

	sprintf(soundGamePath, "%s/SOUND", gameDataPath.c_str());

	soundCardOk = false;
	if (!soundAble_E3798)
		return;
	SoundNumber_E37B6 = soundFreqType2_E37B4;
	if (!soundFreqType2_E37B4)
	{
		if (!musicAble_E37FC)
		{
			if (soundInitialized_E37B8)
				AilShutdown_919C0();
		}
		soundAble_E3798 = false;
		soundActive_E3799 = false;
		myprintf("\nCould not load any digital samples\n");
		return;
	}
	if (!soundInitialized_E37B8)
	{
		//removed
		//sub_90F60();//Get act path
		//sub_9D3F0_set_malloc_type(sub_83CD0_malloc2);//Set malloc Function
		//v3 = sub_9D420(( (*)(void*))sub_83E80_freemem4);
		//((void (*)(int (*)(int)))loc_917D0)(v3);
		//test removing InitAilDebugFile_917D0(/*v3*/);
		//removed

		//fixed
		preference_181DAC[0] = 0xc8;
		preference_181DAC[1] = 0x01;//DB0
		preference_181DAC[2] = 0x800;//DB4
		preference_181DAC[3] = 0x64;//DB8
		preference_181DAC[4] = 0x10;//DBC
		preference_181DAC[5] = 0x64;//DC0
		preference_181DAC[6] = 0x28f;//DC4
		preference_181DAC[7] = 0x00;//DC8
		preference_181DAC[8] = 0x00;//DCC
		preference_181DAC[9] = 0x01;//DD0
		preference_181DAC[10] = 0x00;//DD4
		preference_181DAC[11] = 0x78;//DD8
		preference_181DAC[12] = 0x08;//DDC
		preference_181DAC[13] = 0x7f;//DE0
		preference_181DAC[14] = 0x01;//DE4
		preference_181DAC[15] = 0x00;//DE8
		preference_181DAC[16] = 0x02;//DEC
		preference_181DAC[17] = 0x01;//DF0
		preference_181DAC[18] = 0x01;//DF4
		//fixed

		soundInitialized_E37B8 = 1;
	}

	if (!DirExists(soundGamePath))
	{
		soundAble_E3798 = false;
		soundActive_E3799 = false;
		if (musicAble_E37FC && musicLoaded_E37FE)
		{
			EndMusic_99C90();
		}
		else
		{
			musicAble_E37FC = false;
			musicActive_E37FD = false;
			AilShutdown_919C0();
		}
		return;
	}
	mdSound = mygetenv("MDSOUND");
	if (mdSound)
	{
		sscanf((char* const)mdSound, "%s %x %d %d %d", mdSoundPar1, &ioParms.IO, &ioParms.IRQ, &ioParms.DMA_8_bit, &ioParms.DMA_16_bit);
		hDigSoundEffectsDriver_180B48 = AilInstallDigDriverFile_93330(mdSoundPar1, &ioParms);

		if (!hDigSoundEffectsDriver_180B48)
		{
			if (!musicAble_E37FC)
				AilShutdown_919C0();
			soundAble_E3798 = false;
			soundActive_E3799 = false;
			return;
		}
		sprintf(soundEffectsAILSettings.driver_name, "%s", mdSoundPar1);
		midiPort_180B30 = ioParms.IO;//fixed
		AilUninstallDigDriver_93480(hDigSoundEffectsDriver_180B48);
		soundCardOk = true;
	}
	else
	{
		char digPath[MAX_PATH];
		sprintf(digPath, "%s/DIG.INI", soundGamePath);
		if (AilReadIniFile_92190(&soundEffectsAILSettings, digPath)) // sound driver
		{
			if (!_stricmp(soundEffectsAILSettings.driver_name, "None"))//351ab0
			{
				if (!musicAble_E37FC)
					AilShutdown_919C0();
				soundAble_E3798 = false;
				soundActive_E3799 = false;
				return;
			}
			if (!AilInstallDigIni_931F0(&hDigSoundEffectsDriver_180B48, digPath))//351b48
			{
				AilUninstallDigDriver_93480(hDigSoundEffectsDriver_180B48);
				soundCardOk = true;
			}
			
			//fix hqsound
			for (int i = 0; i < hDigSoundEffectsDriver_180B48->n_samples_24; i++)
				hDigSoundEffectsDriver_180B48->samples_23[i].start_44mhz = nullptr;
			//fix hqsound
		}
		if (!soundCardOk)
		{
			if (!musicAble_E37FC)
				AilShutdown_919C0();
			soundAble_E3798 = false;
			soundActive_E3799 = false;
			return;
		}
	}

	//sub_90F20 //set directory
	LoadSoundsWithFallback_8D800();
	if (SoundNumber_E37B6)
	{
		switch (SoundNumber_E37B6) {
			case 0:
				soundAble_E3798 = false;
				soundActive_E3799 = false;
				myprintf("\nCould not load any digital samples\n");
				return;
			case 800:
				soundFrequence_E37BC = 11025;//800
				soundDriverLoaded_E37AE = 0;
				break;
			case 811:
				soundFrequence_E37BC = 11025;//811
				soundDriverLoaded_E37AE = 0;
				break;
			case 822:
				soundFrequence_E37BC = 22050;//822
				soundDriverLoaded_E37AE = 0;
				break;
			case 1611:
				soundFrequence_E37BC = 11025;//1611
				soundDriverLoaded_E37AE = 1;
				break;
			case 1622:
				soundFrequence_E37BC = 22050;//1622
				soundDriverLoaded_E37AE = 1;
				break;
			case 1644:
				soundFrequence_E37BC = 44100;//1644
				soundDriverLoaded_E37AE = 1;
				break;
		}
			
		AilSetPreference_91A80(0, 200);
		AilSetPreference_91A80(1, soundFrequence_E37BC);
		AilSetPreference_91A80(3, 100);
		AilSetPreference_91A80(4, MaxSoundBufferChannels_E3794 + 1);
		AilSetPreference_91A80(5, 127);
		AilSetPreference_91A80(6, 655);
		if (soundFlag_E379C)
			AilSetPreference_91A80(7, 1);
		else
			AilSetPreference_91A80(7, 0);
		if (!autoScanForSoundHardware_E379B)
			AilSetPreference_91A80(17, 0);
		if (soundDriverLoaded_E37AE)
		{
			AilSetPreference_91A80(8, 1);
			AilSetPreference_91A80(9, 1);
		}
		else
		{
			AilSetPreference_91A80(8, 0);
			AilSetPreference_91A80(9, 0);
		}

		hDigSoundEffectsDriver_180B48 = AilInstallDigDriverFile_93330(soundEffectsAILSettings.driver_path, &ioParms_181D90);
		if (hDigSoundEffectsDriver_180B48)
		{
			if (soundAble_E3798)
			{
				SoundBuffer3EndIdx_180B4C = MaxSoundBufferChannels_E3794;
				for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
				{
					SoundBuffer3_180750[i] = AilAllocateSampleHandle_93510(hDigSoundEffectsDriver_180B48);
					SoundBuffer3_180750[i]->len_4_5[1] = 0;
					SoundBuffer3_180750[i]->start_44mhz = nullptr;
					SoundBuffer3_180750[i]->channel = i;
					SoundBuffer3_180750[i]->id_9 = 0;
				}
				soundLoaded_E379A = true;
				SetSoundVolume_8E470(defaultVolume_E37B0);
			}
		}
		else
		{
			if (!musicAble_E37FC)
				AilShutdown_919C0();
			soundAble_E3798 = false;
			soundActive_E3799 = false;
			FreeMem_83E80((uint8_t*)soundIndex_E37A0);
			numOfLoadedSounds_E37A4 = 0;
			FreeMem_83E80(soundBuffer1_E37A8);
		}
	}
	else
	{
		if (!musicAble_E37FC)
			AilShutdown_919C0();
		soundAble_E3798 = false;
		soundActive_E3799 = false;
		myprintf("\nCould not load any digital samples\n");
	}
}

//----- (0008D800) --------------------------------------------------------
void LoadSoundsWithFallback_8D800()//26E800
{
	bool runAgain = true;

	while (runAgain)
	{
		runAgain = LoadSounds_84300(defaultSoundIndex_E37AC);
		if (runAgain)
		{
			switch (SoundNumber_E37B6)
			{
				case 800:
					SoundNumber_E37B6 = 0;//800
					return;
				case 811:
					SoundNumber_E37B6 = 800;//811
					break;
				case 822:
					SoundNumber_E37B6 = 1611;//822
					break;
				case 1611:
					SoundNumber_E37B6 = 811;//1611
					break;
				case 1622:
					SoundNumber_E37B6 = 822;//1622
					break;
				case 1644:
					SoundNumber_E37B6 = 1622;//1644
					break;
			}
		}
	}
}

//----- (0008D8F0) --------------------------------------------------------
void EndSample_8D8F0()//26e8f0
{
	if (soundAble_E3798 && soundActive_E3799)
	{
		StopTimer_8F850(0);//270850
		for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
		{
			AilEndSample_93D00(SoundBuffer3_180750[i]);//274d00
			SoundBuffer3_180750[i]->vol_scale_18[0][0] = 0;
			SoundBuffer3_180750[i]->id_9 = 0;
			SoundBuffer3_180750[i]->flags_14 = 0;
			SoundBuffer3_180750[i]->vol_scale_18[0][2] = 0;
			SoundBuffer3_180750[i]->vol_scale_18[0][3] = 0;
		}
	}
	StopMainSample_9F040();
}

//----- (0008D970) --------------------------------------------------------
void InitMusic_8D970()//26e970
{
	IO_PARMS ioParms = {}; // [esp+90h] [ebp-38h]
	char soundCdPath[MAX_PATH];
	char soundGamePath[MAX_PATH];

	char mdMusicPar1[16];

	sprintf(soundCdPath, "%s/SOUND", cdDataPath.c_str());
	sprintf(soundGamePath, "%s/SOUND", gameDataPath.c_str());

	const char* mdMusic = nullptr;
	bool musicCardOk = false;
	if (!musicAble_E37FC)
		return;
	if (!soundInitialized_E37B8)
	{
		//removed
		//sub_9D3F0_set_malloc_type(sub_83CD0_malloc2); fix it
		//v3 = sub_9D420((int (*)(int))sub_83E80_freemem4);
		//((void (/*__fastcall*/ *)(int (*)(int)))loc_917D0)(v3);
		//removed
		soundInitialized_E37B8 = 1;
	}
	AilSetPreference_91A80(11, 120);
	AilSetPreference_91A80(12, 1);
	AilSetPreference_91A80(13, 127);
	AilSetPreference_91A80(14, 1);
	AilSetPreference_91A80(15, 0);
	AilSetPreference_91A80(16, 12);
	if (!autoScanForSoundHardware_E379B)
		AilSetPreference_91A80(17, 0);

	char samplesPath[MAX_PATH];
	sprintf(samplesPath, "%s/SAMPLE", soundCdPath);
	AilSetGtlFilenamePrefix_96AE0(samplesPath);
	if (!DirExists(soundCdPath))
	{
		musicAble_E37FC = false;
		musicActive_E37FD = false;
		if (soundAble_E3798 && soundLoaded_E379A)
		{
			EndSounds_99C10();
		}
		else
		{
			soundAble_E3798 = false;
			soundActive_E3799 = false;
			AilShutdown_919C0();
		}
		return;
	}
	mdMusic = mygetenv("MDMUSIC");
	if (mdMusic)
	{
		sscanf((char* const)mdMusic, "%s %x %d %d %d", mdMusicPar1, &ioParms.IO, &ioParms.IRQ, &ioParms.DMA_8_bit, &ioParms.DMA_16_bit);
		hMdiMusicDriver_180C7C = AilInstakkMidiDriverFile_95850(mdMusicPar1, &ioParms);
		if (!hMdiMusicDriver_180C7C)
		{
			if (!soundAble_E3798)
				AilShutdown_919C0();
			musicAble_E37FC = false;
			musicActive_E37FD = false;
			return;
		}
		sprintf(textBuffer_180BE0, "%s", mdMusicPar1);
		musicCardOk = true;
	}
	else
	{
		char musicMdiPath[MAX_PATH];
		sprintf(musicMdiPath, "%s/MDI.INI", soundGamePath);
		if (AilReadIniFile_92190(&musicAILSettings, musicMdiPath)) //driver
		{
			//the AIL_INI of the original lies at 0x180B60, its driver name is 0x180BE0
			sprintf(textBuffer_180BE0, "%s", musicAILSettings.driver_name);
			if (!_stricmp(musicAILSettings.driver_name, "None"))
			{
				if (!soundAble_E3798)
					AilShutdown_919C0();
				musicAble_E37FC = false;
				musicActive_E37FD = false;
				return;
			}
			if (!AilInstallMidiIni_95710(&hMdiMusicDriver_180C7C, musicMdiPath))
				musicCardOk = true;
		}
		if (!musicCardOk)
		{
			if (!soundAble_E3798)
				AilShutdown_919C0();
			musicAble_E37FC = false;
			musicActive_E37FD = false;
			return;
		}
	}

	m_hMusicSequence_180C78 = AilAllocateSequenceHandle_95A30(hMdiMusicDriver_180C7C);//driver
	bool isDriver = false;
	if (!_stricmp(musicAILSettings.driver_name, "ADLIB.MDI"))
	{
		musicDriverType_180C84 = 'f';
		isDriver = true;		
	}
	else if (!_stricmp(musicAILSettings.driver_name, "ADLIBG.MDI"))
	{
		musicDriverType_180C84 = 'f';
		isDriver = true;
	}
	else if (!_stricmp(musicAILSettings.driver_name, "OPL3.MDI"))
	{
		musicDriverType_180C84 = 'f';
		isDriver = true;
	}
	else if (!_stricmp(musicAILSettings.driver_name, "PAS.MDI"))
	{
		musicDriverType_180C84 = 'f';
		isDriver = true;
	}
	else if (!_stricmp(musicAILSettings.driver_name, "PASPLUS.MDI"))
	{
		musicDriverType_180C84 = 'f';
		isDriver = true;
	}
	else if (!_stricmp(musicAILSettings.driver_name, "SBLASTER.MDI"))
	{
		musicDriverType_180C84 = 'f';
		isDriver = true;
	}
	else if (!_stricmp(musicAILSettings.driver_name, "SBPRO1.MDI"))
	{
		musicDriverType_180C84 = 'f';
		isDriver = true;
	}
	else if (!_stricmp(musicAILSettings.driver_name, "SBPRO2.MDI"))
	{
		musicDriverType_180C84 = 'f';
		isDriver = true;
	}
	else if (!_stricmp(musicAILSettings.driver_name, "ESFM.MDI"))
	{
		musicDriverType_180C84 = 'f';
		isDriver = true;
	}
	else if (!_stricmp(musicAILSettings.driver_name, "SBAWE32.MDI"))
	{
		musicDriverType_180C84 = 'w';
		InitAWE32_9F740((char*)"Bullfrog");
		if (!awe32Initialized_E3815)
			musicDriverType_180C84 = 'g';
		isDriver = true;
	}
	else if (!_stricmp(musicAILSettings.driver_name, "MPU401.MDI"))
	{
		musicDriverType_180C84 = 'g';
		isDriver = true;
	}
	else if (!_stricmp(musicAILSettings.driver_name, "SNDSCAPE.MDI"))
	{
		musicDriverType_180C84 = 'g';
		isDriver = true;
	}
	else if (!_stricmp(musicAILSettings.driver_name, "MT32MPU.MDI"))
	{
		musicDriverType_180C84 = 'r';
		isDriver = true;
	}
	else if (!AilMdiDriverType_969A0(hMdiMusicDriver_180C7C))
	{
		musicDriverType_180C84 = 'g';
		isDriver = true;
	}
	else if (AilMdiDriverType_969A0(hMdiMusicDriver_180C7C) == 1 || AilMdiDriverType_969A0(hMdiMusicDriver_180C7C) == 2)
	{
		musicDriverType_180C84 = 'f';
		isDriver = true;
	}
	if (isDriver)
	{
		if (musicAble_E37FC && InitMusicBank_8EAD0(musicChannel_E3814))
		{
			if (awe32Initialized_E3815 == 1)
			{
				ResetAwe32_9FA80();
				awe32Initialized_E3815 = 0;
			}
			AilUninstallMidiDriver_959A0(hMdiMusicDriver_180C7C);
			if (!soundAble_E3798)
				AilShutdown_919C0();
			musicAble_E37FC = false;
			musicActive_E37FD = false;
			myprintf("\nError opening music files\n");
		}
		else
		{
			musicLoaded_E37FE = true;
			SetMusicVolume_8E410(musicVolume_E37F8);
		}
		return;
	}
	AilUninstallMidiDriver_959A0(hMdiMusicDriver_180C7C);
	if (!soundAble_E3798)
		AilShutdown_919C0();
	musicAble_E37FC = false;
	musicActive_E37FD = false;
	myprintf("\nError driver not supported\n");
}

//----- (0008E020) --------------------------------------------------------
void StopMusic_8E020()//26f020
{
	StopMenuMusic();
	if (musicAble_E37FC && musicActive_E37FD && songCurrentlyPlaying_E3802)
	{
		if (warMusicFading_E3818)
			AilReleaseTimer_92DC0(MusicTimerIdx_180C80);
		UpdateMusicTimer_E3819 = false;
		warMusicFading_E3818 = 0;
		warMusicFadeState_E3817 = 1;
		warMusicVolume_E3816 = 0;
		warMusicFadeStep_E381A = -1;
		if (AilSequenceStatus_96170(m_hMusicSequence_180C78) != 2)
		{
			AilStopSequence_95DE0(m_hMusicSequence_180C78);
			AilEndSequence_95F00(m_hMusicSequence_180C78);
		}
		songCurrentlyPlaying_E3802 = 0;
	}
}

int MusicTriggerCallback_8E0D0(HSEQUENCE  /*hSequence*/, int a2, int a3)//26f0d0
{
	if (!a3)
	{
		UpdateMusicTimer_E3819 = true;
		AilSendChannelVoiceMessage_98360(hMdiMusicDriver_180C7C, m_hMusicSequence_180C78, a2 | 0xB0, 11, 0);
		byte_180C90[a2] = 1;
	}
	if (a3 == 1)
	{
		AilStopSequence_95DE0(m_hMusicSequence_180C78);
		AilSendChannelVoiceMessage_98360(hMdiMusicDriver_180C7C, m_hMusicSequence_180C78, a2 | 0xB0, 0, 1);
		AilResumeSequence_95E70(m_hMusicSequence_180C78);
	}
	return 0;
}

static void FreeGmMusicBank()
{
	if (gmMusicHeader)
	{
		FreeMem_83E80((uint8_t*)gmMusicHeader);
		gmMusicHeader = nullptr;
	}
	if (gmMusicData)
	{
		FreeMem_83E80(gmMusicData);
		gmMusicData = nullptr;
	}
}

//the GM version of the bank whose header entry is at the file position; the position stays for the AWE32 version
static void LoadGmMusicBank(FILE* filehandle)
{
	FreeGmMusicBank();
	const long bankPos = myftell(filehandle);
	if (LoadMusicTrack(filehandle, 0))
	{
		gmMusicHeader = musicHeader_E3808;
		gmMusicData = musicData_E3810;
		musicHeader_E3808 = nullptr;
		musicData_E3810 = nullptr;
	}
	DataFileIO::Seek(filehandle, bankPos, 0);
}

//----- (0008E160) --------------------------------------------------------
void StartMusic_8E160(int track, int volume, bool animation)//26f160
{
	if (track == 4 && !animation && musicAble_E37FC && musicActive_E37FD) // of the menu
	{
		if (IsMenuMusicPlaying())
			return;
		const std::vector<uint8_t> music = DlcMenuMusic();
		if (!music.empty())
		{
			StopMusic_8E020();
			if (PlayMenuMusic(music, musicVolume_E37F8))
				return;
		}
	}
	StopMenuMusic();
	const bool gm = animation && gmMusicHeader != nullptr;
	if (musicAble_E37FC && musicActive_E37FD && track <= m_iNumberOfTracks && (songCurrentlyPlaying_E3802 != track || songIsGm != gm))
	{
		type_E3808_music_header* header = gm ? gmMusicHeader : musicHeader_E3808;
		songIsGm = gm;
		if (warMusicFading_E3818)
			AilReleaseTimer_92DC0(MusicTimerIdx_180C80);
		UpdateMusicTimer_E3819 = false;
		warMusicFading_E3818 = 0;
		warMusicFadeState_E3817 = 1;
		warMusicVolume_E3816 = 0;
		warMusicFadeStep_E381A = -1;
		if (songCurrentlyPlaying_E3802)
		{
			if (AilSequenceStatus_96170(m_hMusicSequence_180C78) != 2)
			{
				AilStopSequence_95DE0(m_hMusicSequence_180C78);
				AilEndSequence_95F00(m_hMusicSequence_180C78);
			}
			songCurrentlyPlaying_E3802 = 0;
		}
		//track_10[] begins with track 1 (LoadMusicTrack), the original reads E3808 + track * 32 + 0x12
		AilInitSequence_95C00(m_hMusicSequence_180C78, header->trackTable_8.track_10[awe32Music ? (track > 0 ? track - 1 : 0) : track].xmiData_0, 0, track);
		AilRegisterTriggerCallback_97670(m_hMusicSequence_180C78, reinterpret_cast<void*>(MusicTriggerCallback_8E0D0));

		if (awe32Music)
		{
			for (int i = 0; i < 16; i++)
			{
				byte_180C90[i] = 0;
				AilSendChannelVoiceMessage_98360(hMdiMusicDriver_180C7C, m_hMusicSequence_180C78, i | 0xB0, 0, 0);
				AilSendChannelVoiceMessage_98360(hMdiMusicDriver_180C7C, m_hMusicSequence_180C78, i | 0xB0, 7, 0);
				AilSendChannelVoiceMessage_98360(hMdiMusicDriver_180C7C, m_hMusicSequence_180C78, i | 0xE0, 0, 64);
				AilSendChannelVoiceMessage_98360(hMdiMusicDriver_180C7C, m_hMusicSequence_180C78, i | 0xB0, 11, 127);
				AilSendChannelVoiceMessage_98360(hMdiMusicDriver_180C7C, m_hMusicSequence_180C78, i | 0xB0, 1, 0);
				AilSendChannelVoiceMessage_98360(hMdiMusicDriver_180C7C, m_hMusicSequence_180C78, i | 0xB0, 91, 0);
				AilSendChannelVoiceMessage_98360(hMdiMusicDriver_180C7C, m_hMusicSequence_180C78, i | 0xB0, 93, 0);
			}
			if (volume < 127)
				AilAPISetSequenceVolume_A8360(m_hMusicSequence_180C78, volume, 0);
			AilStartSequence_95D50(m_hMusicSequence_180C78, track);
			songCurrentlyPlaying_E3802 = track;
			return;
		}

		//fix call at now,It should be called when we encounter a tag in the MIDI
		typedef int (*TriggerFunc)(HSEQUENCE, int, int);
		((TriggerFunc)m_hMusicSequence_180C78->trigger_callback_8_32)(nullptr, 0, 0);
		//fix call at now,It should be called when we encounter a tag in the MIDI

		if (volume < 127)
			AilSetSequenceVolume_96030(volume, -1);

		AilStartSequence_95D50(m_hMusicSequence_180C78, track);
		songCurrentlyPlaying_E3802 = track;
	}
}

int InitializeCdDriver_85E40()
{
	//int16_t result;

	if (cdDriveStatus_E2A24)
		return 1;
	//x_DWORD_17FF10 = 4096;//ax
	Int386Request_17FF0C = 256;//bx - size
	//int386(49, (REGS*)&Int386Request_17FF0C, (REGS*)&Int386Request_17FF0C);
	//cdDriveStatus_E2A24 = Int386Request_17FF0C;//2B3A24 AA0
	//x_WORD_17FF5A = x_WORD_17FF18;//350F5A 1C8
	//LOBYTE(result) = cdBuffer_17FF24 == 0;//desriptor
	//HIBYTE(result) = 0;
	//return result;
	//int size = 0x1000;
	//if (cdDriveStatus_E2A24)//==0
	//	return 1;
	//cdDriveStatus_E2A24 = (uint8_t*)malloc(size * 16 * sizeof(uint8_t));
	//return size & 0xff;
	return 1;
}

int QueryInstalledCdDrives_86010()
{
	//x_DWORD_17FF38 = 0;//not changed
	MscdexCommand_17FF44 = 0x1500; //Install Check
	Int386Request_17FF0C = 0x300;
	x_DWORD_17FF10 = 47;
	//x_DWORD_17FF14 = 0;//not changed
	//x_DWORD_17FF20 = x_DWORD_17FF28;//350f28 //not changed
	//int386(0x31, (REGS*)&Int386Request_17FF0C, (REGS*)&Int386Request_17FF0C);
	//if (x_DWORD_17FF10 == 0)
	//	x_DWORD_17FF38 = 0;

	//x_WORD_1803EA = x_DWORD_17FF38;//0
	//cdDrive_1803EC = x_DWORD_17FF40;//0
	//return x_DWORD_17FF38;
	return 1;
}

char QueryCdAudioStatus_86930(uint16_t a1)
{
	//int v2; // esi
	//__int16 v3; // ax

	if (!cdSpeechEnabled_E2A28)
		return 0;

	//if (!cdDriveReady_E2A6C || !x_DWORD_E2A70)
	//	return 0;
	//v2 = 16 * x_DWORD_E2A70;
	//*(x_BYTE*)v2 = 13;
	//v3 = x_DWORD_E2A70;
	//*(x_BYTE*)(v2 + 1) = 0;
	//*(x_BYTE*)(v2 + 2) = -120;
	//*(x_WORD*)(v2 + 3) = 0;
	//x_WORD_17FF4A = v3;
	//x_DWORD_17FF38 = 0;
	x_DWORD_17FF10 = 47;
	//x_DWORD_17FF14 = 0;
	//x_DWORD_17FF20 = x_DWORD_17FF28;
	x_DWORD_17FF40 = a1;
	Int386Request_17FF0C = 0x300;
	MscdexCommand_17FF44 = 0x1510; //Drive Request (Low-Level)
	//int386(0x31, (REGS*)&Int386Request_17FF0C, (REGS*)&Int386Request_17FF0C);
	//	*unk_180460ar = *(x_DWORD*)v2;
	//	v2 += 4;
	//	*((x_DWORD*)unk_180460ar + 1) = *(x_DWORD*)v2;
	//	v2 += 4;
	//	*((x_DWORD*)unk_180460ar + 2) = *(x_DWORD*)v2;
	//	*((x_BYTE*)unk_180460ar + 12) = *(x_BYTE*)(v2 + 4);
	//return x_WORD_180463;
	return 1;
}

void CloseCdDriver_85F00()//267bd0
{
	//char result; // al
	//result = 1;//fix it
	//if (cdDriveReady_E2A6C)//2B3A6C - D5020000A11A0000
//		result = FreeMemory_85F00(cdDriveReady_E2A6C);//264CDC - 266070
	/*if (x_DWORD_E2A70)
		result = FreeMemory_85F00(x_DWORD_E2A70);*/
	cdSpeechEnabled_E2A28 = 0;
	//cdDriveReady_E2A6C = 0;
	//x_DWORD_E2A70 = 0;
	//return result;
}

bool CheckReadyCdDriveIsReady_85FD0()
{
	int16_t v0; // ax

	cdDriveReady_E2A6C = SendCdDriveCommand_85EB0(2);
	v0 = SendCdDriveCommand_85EB0(256);
	//x_DWORD_E2A70 = v0;
	return cdDriveReady_E2A6C && v0;
}

int16_t SendCdDriveCommand_85EB0(int16_t command)
{
	//__int16 result; // ax

	//LOWORD(x_DWORD_17FF10) = command;
	LOWORD(Int386Request_17FF0C) = 256;
	//int386(49, (DWORD)&Int386Request_17FF0C, (DWORD)&Int386Request_17FF0C);
	//if (cdBuffer_17FF24)
	//	result = 0;
	//else
	//	result = Int386Request_17FF0C;
	//return result;
	return 1;
}

bool StopCdPlayback_86860(uint16_t a1)
{
	int v2; // esi
	//__int16 v3; // ax

	if (!cdSpeechEnabled_E2A28)
		return 0;
	//if (!cdDriveReady_E2A6C || !x_DWORD_E2A70)
	//	return 0;
	//v2 = 16 * x_DWORD_E2A70;
	//*(x_BYTE*)v2 = 13;
	//v3 = x_DWORD_E2A70;
	//*(x_BYTE*)(v2 + 1) = 0;
	//*(x_BYTE*)(v2 + 2) = -123;
	//*(x_WORD*)(v2 + 3) = 0;
	//x_WORD_17FF4A = v3;
	//x_DWORD_17FF38 = 0;
	x_DWORD_17FF10 = 47;
	//x_DWORD_17FF14 = 0;
	//x_DWORD_17FF20 = x_DWORD_17FF28;
	x_DWORD_17FF40 = a1;
	Int386Request_17FF0C = 0x300;
	MscdexCommand_17FF44 = 0x1510; //Drive Request (Low-Level)
	//int386(0x31, (REGS*)&Int386Request_17FF0C, (REGS*)&Int386Request_17FF0C);//Return Physical Display Parms
	//*unk_180452ar = *(x_DWORD*)v2;
	//v2 += 4;
	//*((x_DWORD*)unk_180452ar + 1) = *(x_DWORD*)v2;
	//v2 += 4;
	//*((x_DWORD*)unk_180452ar + 2) = *(x_DWORD*)v2;
	//*((x_BYTE*)unk_180452ar + 12) = *(x_BYTE*)(v2 + 4);
	return EndPlayingCdTrackSegment();
}

int16_t QueryCdTracks_86270(uint16_t a1)
{
	//int v1; // ecx
	//int16_t result; // ax
	//char* v3; // esi
	//int v4; // ebx
	//if (!cdDriveReady_E2A6C)
	//	return 0;
	//v1 = x_DWORD_E2A70;
	//if (!x_DWORD_E2A70)
	//	return 0;
	//v3 = (char*)(16 * cdDriveReady_E2A6C);
	//*v3 = 26;
	//v3[1] = 0;
	//v3[2] = 3;
	//*(x_WORD*)(v3 + 3) = 0;
	//v3[13] = 0;
	//*((x_WORD*)v3 + 9) = 7;
	//*((x_WORD*)v3 + 10) = 0;
	//*(x_DWORD*)(v3 + 22) = 0;
	//v4 = 16 * v1;
	//*(x_DWORD*)(v3 + 14) = v1 << 16;
	//*(x_BYTE*)(16 * v1) = 10;
	//x_WORD_17FF58 = 0;
	//x_WORD_17FF56 = 0;
	//x_WORD_17FF4A = cdDriveReady_E2A6C;
	//x_DWORD_17FF38 = 0;
	//x_DWORD_17FF14 = 0;
	x_DWORD_17FF10 = 47;
	x_DWORD_17FF40 = a1;
	MscdexCommand_17FF44 = 0x1510; //Drive Request (Low-Level)
	Int386Request_17FF0C = 0x300;
	//x_DWORD_17FF20 = x_DWORD_17FF28;
	//int386(0x31, (REGS*)&Int386Request_17FF0C, (REGS*)&Int386Request_17FF0C);
	//qmemcpy(unk_1803C0x, v3, 0x1Au);
	//result = x_WORD_1803C3;
	//*unk_180470ar = *(x_DWORD*)v4;
	//*((x_WORD*)unk_180470ar + 2) = *(x_WORD*)(v4 + 4);
	//*((x_BYTE*)unk_180470ar + 6) = *(x_BYTE*)(v4 + 6);
	//return result;

	MinTrackIdx_180471 = 0;
	MaxTrackIdx_180472 = GetCdTrackCount();
	return MaxTrackIdx_180472;
}

int CheckCdDrive_86550()
{
	//x_WORD_17FF38 = 0;
	//x_WORD_17FF44 = 5388;
	//x_WORD_17FF0C = 768;
	//x_WORD_17FF10 = 47;
	//x_WORD_17FF14 = 0;
	//x_WORD_17FF20 = (int)&unk_17FF28;
	//int386(49, (DWORD)&x_WORD_17FF0C, (DWORD)&x_WORD_17FF0C);
	//return x_WORD_17FF38;

	return AreCdTracksAvailable() == true ? 1 : 0;
}

char PlayCdAudio_86780(uint16_t a1, int  /*a2*/, int  /*a3*/)
{
	char* v4; // esi

	if (!cdSpeechEnabled_E2A28)
		return 0;
	//if (!cdDriveReady_E2A6C || !x_DWORD_E2A70)
	//	return 0;
	//v4 = (char*)(16 * x_DWORD_E2A70);
	//*v4 = 22;
	//v4[1] = 0;
	//v4[2] = -124;
	//*(x_WORD*)(v4 + 3) = 0;
	//v4[13] = 0;
	//*(x_DWORD*)(v4 + 14) = a2;
	//*(x_DWORD*)(v4 + 18) = a3;*/
	//x_DWORD_17FF38 = 0;
	x_DWORD_17FF10 = 47;
	//x_DWORD_17FF14 = 0;
	//x_WORD_17FF4A = x_DWORD_E2A70;
	//x_DWORD_17FF20 = x_DWORD_17FF28;
	x_DWORD_17FF40 = a1;
	Int386Request_17FF0C = 0x300;
	MscdexCommand_17FF44 = 0x1510; //Drive Request (Low-Level)
	//int386(0x31, (REGS*)&Int386Request_17FF0C, (REGS*)&Int386Request_17FF0C);//joystick nebo grafika
	//qmemcpy(unk_1803A8x, v4, 0x16u);
	//return x_WORD_1803AB;
	return 1;
}

void InitCdAudioRequest_86460(uint16_t a1)
{
	//int v1; // ecx
	//__int16 result; // ax
	//char* v3; // esi
	//int v4; // ebx
	//__int16 v5; // ax

	/*if (!cdDriveReady_E2A6C)
		return;
	v1 = x_DWORD_E2A70;
	if (!x_DWORD_E2A70)
		return;
	v3 = (char*)(16 * cdDriveReady_E2A6C);*/
	/* *v3 = 26;
	v3[1] = 0;
	v3[2] = 3;
	*(x_WORD*)(v3 + 3) = 0;
	v3[13] = 0;
	*((x_WORD*)v3 + 9) = 11;
	*((x_WORD*)v3 + 10) = 0;
	*(x_DWORD*)(v3 + 22) = 0;
	v4 = 16 * v1;
	*(x_DWORD*)(v3 + 14) = v1 << 16;
	v5 = cdDriveReady_E2A6C;
	*(x_BYTE*)(16 * v1) = 12;*/
	//x_WORD_17FF4A = v5;
	x_DWORD_17FF38 = 0;
	x_DWORD_17FF10 = 47;
	x_DWORD_17FF14 = 0;
	x_DWORD_17FF40 = a1;
	MscdexCommand_17FF44 = 0x1510; //Drive Request (Low-Level)
	Int386Request_17FF0C = 0x300;
	x_DWORD_17FF20 = x_DWORD_17FF28;
	//int386(0x31, (REGS*)&Int386Request_17FF0C, (REGS*)&Int386Request_17FF0C);//joystick nebo grafika
	//qmemcpy(unk_1803C0x, v3, 0x1Au);
	//result = x_WORD_1803C3;
	/**unk_18048Bar = *(x_DWORD*)v4;
	*((x_DWORD*)&unk_18048Bar + 1) = *(x_DWORD*)(v4 + 4);
	*((x_WORD*)&unk_18048Bar + 4) = *(x_WORD*)(v4 + 8);
	*((x_BYTE*)&unk_18048Bar + 10) = *(x_BYTE*)(v4 + 10);*/
	//return result;
}

int16_t GetCdTrackStatus_86180(uint16_t a1)
{
	//int v1; // ecx
	__int16 result; // ax
	//char* v3; // esi
	//int v4; // ebx
	//__int16 v5; // ax

	//if (!cdDriveReady_E2A6C)
//		return 0;
	/*v1 = x_DWORD_E2A70;
	if (!x_DWORD_E2A70)
		return 0;*/
		/*v3 = (char*)(16 * cdDriveReady_E2A6C);
		*v3 = 26;
		v3[1] = 0;
		v3[2] = 3;
		*(x_WORD*)(v3 + 3) = 0;
		v3[13] = 0;
		*((x_WORD*)v3 + 9) = 5;
		*((x_WORD*)v3 + 10) = 0;
		*(x_DWORD*)(v3 + 22) = 0;
		v4 = 16 * v1;
		*(x_DWORD*)(v3 + 14) = v1 << 16;
		v5 = cdDriveReady_E2A6C;
		*(x_BYTE*)(16 * v1) = 6;*/
		//x_WORD_17FF4A = v5;
	x_DWORD_17FF38 = 0;
	x_DWORD_17FF10 = 47;
	x_DWORD_17FF14 = 0;
	x_DWORD_17FF40 = a1;
	MscdexCommand_17FF44 = 0x1510; //Drive Request (Low-Level)
	Int386Request_17FF0C = 0x300;
	x_DWORD_17FF20 = x_DWORD_17FF28;
	//qmemcpy(unk_1803C0x, v3, 0x1Au);
	//result = x_WORD_1803C3;
	/*unk_180498 = *(x_DWORD*)v4;
	*((x_BYTE*)&unk_180498 + 4) = *(x_BYTE*)(v4 + 4);*/
	//return result;

	if (IsCdTrackPlaying())
		return 1;
	return 256;
}

int16_t QueryCdTrack_86370(uint16_t a1, char  /*a2*/)
{
	//int v2; // ecx
	__int16 result; // ax
	//char* v4; // esi
	//int v5; // ebx

	/*if (!cdDriveReady_E2A6C)
		return 0;
	v2 = x_DWORD_E2A70;
	if (!x_DWORD_E2A70)
		return 0;
	v4 = (char*)(16 * cdDriveReady_E2A6C);
	*v4 = 26;
	v4[1] = 0;
	v4[2] = 3;
	*(x_WORD*)(v4 + 3) = 0;
	v4[13] = 0;
	*((x_WORD*)v4 + 9) = 7;
	*((x_WORD*)v4 + 10) = 0;
	*(x_DWORD*)(v4 + 22) = 0;
	v5 = 16 * v2;
	*(x_DWORD*)(v4 + 14) = v2 << 16;*/
	/* *(x_BYTE*)v5 = 11;
	*(x_BYTE*)(v5 + 1) = a2;*/
	x_DWORD_17FF38 = 0;
	x_DWORD_17FF10 = 47;
	//x_WORD_17FF4A = cdDriveReady_E2A6C;
	x_DWORD_17FF14 = 0;
	x_DWORD_17FF40 = a1;
	MscdexCommand_17FF44 = 0x1510; //Drive Request (Low-Level)
	Int386Request_17FF0C = 0x300;
	x_DWORD_17FF20 = x_DWORD_17FF28;

	//0x31 //DPMI Memory information
	//int386(0x31, (REGS*)&Int386Request_17FF0C, (REGS*)&Int386Request_17FF0C);//joystick, or graphics
	//qmemcpy(unk_1803C0x, v4, 0x1Au);
	//result = x_WORD_1803C3;
	/* *unk_180484ar = *(x_DWORD*)v5;
	*((x_WORD*)&unk_180484ar + 2) = *(x_WORD*)(v5 + 4);
	*((x_BYTE*)&unk_180484ar + 6) = *(x_BYTE*)(v5 + 6);*/
	//return result;
	return 1;
}

//----- (0008E410) --------------------------------------------------------
void SetMusicVolume_8E410(int master_volume)//26f410
{
	if (musicAble_E37FC)
	{
		if (musicLoaded_E37FE)
		{
			if (master_volume != musicVolume_E37F8 && master_volume <= 127 && master_volume >= 0)
			{
				AilSetXMidiMasterVolume_96670(master_volume);
				SetMenuMusicVolume(master_volume);
				musicVolume_E37F8 = master_volume;
			}
		}
	}
}

//----- (0008E470) --------------------------------------------------------
void SetSoundVolume_8E470(int volume)//26f470
{
	if (soundAble_E3798)
	{
		if (soundLoaded_E379A)//2b479a
		{
			if (volume != defaultVolume_E37B0 && volume <= 127 && volume >= 0)
			{
				AilDigitalMasterVolume_94650(volume);
				defaultVolume_E37B0 = volume;
			}
		}
	}
}

//----- (00090FD0) --------------------------------------------------------
void InitSoundAndMusic_90FD0()//271fd0
{
	InitSound_8D290();
	InitMusic_8D970();
	if (!_stricmp(soundEffectsAILSettings.driver_name, "SB16.DIG"))
		InitAWE32orMPU401_91010();
}

//----- (00091010) --------------------------------------------------------
void InitAWE32orMPU401_91010()
{
	if (midiPort_180B30 == 544)
	{
		x_outp(midiPort_180B30 + 4, 48);
		mixerSave_E39A4 = x_inp(midiPort_180B30 + 5) >> 3;
		x_outp(midiPort_180B30 + 4, 49);
		mixerSave_E39A6 = x_inp(midiPort_180B30 + 5) >> 3;
		x_outp(midiPort_180B30 + 4, 50);
		mixerSave_E39AC = x_inp(midiPort_180B30 + 5);
		x_outp(midiPort_180B30 + 5, 8 * mixerSave_E39A4 - 32);
		x_outp(midiPort_180B30 + 4, 51);
		mixerSave_E39AE = x_inp(midiPort_180B30 + 5);
		x_outp(midiPort_180B30 + 5, 8 * mixerSave_E39A6 - 32);
		x_outp(midiPort_180B30 + 4, 68);
		mixerSave_E39B0 = x_inp(midiPort_180B30 + 5);
		x_outp(midiPort_180B30 + 5, 96);
		x_outp(midiPort_180B30 + 4, 69);
		mixerSave_E39B2 = x_inp(midiPort_180B30 + 5);
		x_outp(midiPort_180B30 + 5, 96);
		x_outp(midiPort_180B30 + 4, 70);
		mixerSave_E39B4 = x_inp(midiPort_180B30 + 5);
		x_outp(midiPort_180B30 + 5, 120);
		x_outp(midiPort_180B30 + 4, 71);
		mixerSave_E39B6 = x_inp(midiPort_180B30 + 5);
		x_outp(midiPort_180B30 + 5, 120);
		if (!_stricmp(textBuffer_180BE0, "SBAWE32.MDI"))
		{
			x_outp(midiPort_180B30 + 4, 52);
			mixerSave_E39A8 = x_inp(midiPort_180B30 + 5);
			x_outp(midiPort_180B30 + 5, 8 * mixerSave_E39A4 - 24);
			x_outp(midiPort_180B30 + 4, 53);
			mixerSave_E39AA = x_inp(midiPort_180B30 + 5);
			x_outp(midiPort_180B30 + 5, 8 * mixerSave_E39A6 - 24);
		}
		else if (!_stricmp(textBuffer_180BE0, "MPU401.MDI"))
		{
			x_outp(midiPort_180B30 + 4, 52);
			mixerSave_E39A8 = x_inp(midiPort_180B30 + 5);
			x_outp(midiPort_180B30 + 5, 8 * mixerSave_E39A4 - 24);
			x_outp(midiPort_180B30 + 4, 53);
			mixerSave_E39AA = x_inp(midiPort_180B30 + 5);
			x_outp(midiPort_180B30 + 5, 8 * mixerSave_E39A6 - 24);
		}
		else
		{
			x_outp(midiPort_180B30 + 4, 52);
			mixerSave_E39A8 = x_inp(midiPort_180B30 + 5);
			x_outp(midiPort_180B30 + 5, 8 * mixerSave_E39A4 - 8);
			x_outp(midiPort_180B30 + 4, 53);
			mixerSave_E39AA = x_inp(midiPort_180B30 + 5);
			x_outp(midiPort_180B30 + 5, 8 * mixerSave_E39A6 - 8);
		}
		midiInitialized_E39B8 = 1;
	}
}

//----- (00091420) --------------------------------------------------------
void RestoreMixerSettings_91420()
{
	x_outp(midiPort_180B30 + 4, 50);
	x_outp(549, mixerSave_E39AC);
	x_outp(midiPort_180B30 + 4, 51);
	x_outp(midiPort_180B30 + 5, mixerSave_E39AE);
	x_outp(midiPort_180B30 + 4, 52);
	x_outp(midiPort_180B30 + 5, mixerSave_E39A8);
	x_outp(midiPort_180B30 + 4, 53);
	x_outp(midiPort_180B30 + 5, mixerSave_E39AA);
	x_outp(midiPort_180B30 + 4, 68);
	x_outp(midiPort_180B30 + 5, mixerSave_E39B0);
	x_outp(midiPort_180B30 + 4, 69);
	x_outp(midiPort_180B30 + 5, mixerSave_E39B2);
	x_outp(midiPort_180B30 + 4, 70);
	x_outp(midiPort_180B30 + 5, mixerSave_E39B4);
	x_outp(midiPort_180B30 + 4, 71);
	x_outp(midiPort_180B30 + 5, mixerSave_E39B6);
}

//----- (000919C0) --------------------------------------------------------
void AilShutdown_919C0()
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_shutdown()\n");
	UninstallDrivers_9ED70();
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8))
	{
		if (!AilApiBackground_A16A2())
			fclose(ailDebufFile_181BF0);
	}
	--ailIndent_181C04;
}

//----- (00091A80) --------------------------------------------------------
void AilSetPreference_91A80(uint32_t number, int32_t value)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_preference(%d,%d)\n", number, value);
	AilSetPreference_9E6E0(number, value);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		//dbgfprintf(ailDebufFile_181BF0, "Result = %d\n", result);
	}
	--ailIndent_181C04;
}

//----- (00091BD0) --------------------------------------------------------
void AilLock_91BD0()//fix it - remove
{
	AilApiLock_A0EEC();
}

//----- (00091BF0) --------------------------------------------------------
void AilUnlock_91BF0()//fix it - remove
{
	AilApiUnlock_A0EF9();
}

//----- (00091C10) --------------------------------------------------------
uint16_t AilGetRealVect_91C10(uint32_t vectnum)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_get_real_vect(0x%X)\n", vectnum);
	uint16_t result = AilApiGetRealVect_A121D(vectnum);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = 0x%X\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00091D50) --------------------------------------------------------
void AilSetRealVect_91D50(uint32_t vectnum, uint16_t real_ptr)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_real_vect(0x%X,0x%X)\n", vectnum, real_ptr);
	AilApiSetRealVect_A1249(vectnum, real_ptr);
	--ailIndent_181C04;
}

//----- (00091E90) --------------------------------------------------------
void AilRestoreUSE16ISR_91E90(int32_t isr)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_restore_USE16_ISR(%d)\n", isr);
	AilApiRestoreUSE16IISR_A14DB(isr);
	--ailIndent_181C04;
}

//----- (00099C10) --------------------------------------------------------
void EndSounds_99C10()//27ac10
{
	if (soundLoaded_E379A)
	{
		EndSample_8D8F0();
		if (!musicLoaded_E37FE)
			AilShutdown_919C0();
		if (soundIndex_E37A0)
		{
			FreeMem_83E80((uint8_t*)soundIndex_E37A0);
			numOfLoadedSounds_E37A4 = 0;
		}
		if (soundBuffer1_E37A8)
			FreeMem_83E80(soundBuffer1_E37A8);
		soundAble_E3798 = false;
		soundActive_E3799 = false;
		soundLoaded_E379A = false;
	}
}

//----- (00099C90) --------------------------------------------------------
void EndMusic_99C90()//27ac90
{
	if (musicLoaded_E37FE)
	{
		if (songCurrentlyPlaying_E3802)
		{
			AilStopSequence_95DE0((HSEQUENCE)m_hMusicSequence_180C78);
			AilEndSequence_95F00(m_hMusicSequence_180C78);
			songCurrentlyPlaying_E3802 = 0;
		}
		if (awe32Initialized_E3815 == 1)
			ResetAwe32_9FA80();
		if (!soundLoaded_E379A)
			AilShutdown_919C0();
		FreeGmMusicBank();
		if (musicHeader_E3808)
		{
			FreeMem_83E80((uint8_t*)musicHeader_E3808);
			countOfMusicTracks_E380C = 0;
		}
		if (musicData_E3810)
			FreeMem_83E80(musicData_E3810);
		musicAble_E37FC = false;
		musicActive_E37FD = false;
		musicLoaded_E37FE = false;
	}
}

void InitAilDebugFile_917D0()
{
	struct tm* timeptr;
	time_t timer;
	
	ailDebugEnabled_181BF4 = 0;
	ailDebugAll_181BF8 = 0;
	const char* debugFilename = mygetenv("AIL_DEBUG");
	if (!debugFilename)
	{
		SetDefaultAilPreferences_9EC30();
		return;
	}
	if (mygetenv("AIL_SYS_DEBUG"))
		ailDebugAll_181BF8 = 1;
	ailDebufFile_181BF0 = myopent((char*)debugFilename, (char*)"w+t"/*(char*)"haw+t"*/);
	if (!ailDebufFile_181BF0)
	{
		SetDefaultAilPreferences_9EC30();
		return;
	}
	/*if (isatty(*(_DWORD *)(x_DWORD_181BF0_AIL_debugfile + 16)))
		setbuf(x_DWORD_181BF0_AIL_debugfile, 0);*/ // fix
	time(&timer);
	timeptr = (struct tm*)localtime(&timer);
	strcpy(ailDebugStartTime_181C14, asctime(timeptr));
	x_BYTE_181C2C = 0;
	dbgfprintf(ailDebufFile_181BF0, "-----------------------------------------------------------------");
	dbgfprintf(ailDebufFile_181BF0, "Audio Interface Library application usage script generated by AIL", "3.03");
	dbgfprintf(ailDebufFile_181BF0, "Start time: %s", ailDebugStartTime_181C14);
	dbgfprintf(ailDebufFile_181BF0, "-----------------------------------------------------------------");
	SetDefaultAilPreferences_9EC30();
	ailDebugHours_181BFC = 0;
	ailDebugTimer_181C0C = 0;
	ailDebugTime_181C08 = nullptr;
	ailDebugHundredths_181C10 = 0;
	//TimerIdx_181C00 = RegisterTimer_A16AE(sub_91660);
	//AilSetTimerPeriod_A1840(TimerIdx_181C00, 100);
	//StartTimer_A1768(TimerIdx_181C00);
	ailDebugEnabled_181BF4 = 1;
	ailIndent_181C04 = 1;
	DebugSoundTimer_916F0();
	ailIndent_181C04 = 0;
	dbgfprintf(ailDebufFile_181BF0, "AIL_startup()");
}

const char* mygetenv(const char* envName)//27ae33
{
	unsigned int strLenPlus;
	const char* actEnv;

	int envIndex = 0;
	if (envs_E4CC4 && envName)
	{
		strLenPlus = strlen(envName) + 1;
		while (1)
		{
			actEnv = envs_E4CC4[envIndex];
			if (!envs_E4CC4[envIndex])
				break;
			if (!strnicmp(actEnv, envName, strLenPlus - 1) && actEnv[strLenPlus - 1] == '=')
				return &actEnv[strLenPlus];
			envIndex++;
		}
	}
	return 0;
}


//----- (00093330) --------------------------------------------------------
HDIGDRIVER AilInstallDigDriverFile_93330(char* filename, IO_PARMS* IO)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_install_DIG_driver_file(%s,0x%X)\n", filename, IO);
	HDIGDRIVER result = AilApiInstallDigDriverFile_A3600(filename, IO);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = 0x%X\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00093480) --------------------------------------------------------
int AilUninstallDigDriver_93480(HDIGDRIVER dig)//AIL_uninstall_DIG_driver //274480
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_uninstall_DIG_driver(0x%X)\n", dig);
	int result = UninstallDigitalDriver_A37A0(dig);
	--ailIndent_181C04;
	return result;
}

//----- (00093510) --------------------------------------------------------
HSAMPLE AilAllocateSampleHandle_93510(HDIGDRIVER dig)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_allocate_sample_handle(0x%X)\n", dig);
	HSAMPLE result = AllocateSampleHandle_A3820(dig);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = 0x%X\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00093830) --------------------------------------------------------
void AilInitSample_93830(HSAMPLE S)//274830
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_init_sample(0x%X)\n", S);
	InitSample_A38E0(S);
	--ailIndent_181C04;
}

//----- (000938C0) --------------------------------------------------------
int32_t AilSetSampleFile_938C0(HSAMPLE S, uint8_t* pWavData, int32_t block)//2748c0
{
	--ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_sample_file(0x%X,0x%X,%d)\n", S, pWavData, block);

	int32_t result = SetSampleFile_A4B20(S, pWavData, block);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = %d\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00093A10) --------------------------------------------------------
void AilSetSampleAddress_93A10(HSAMPLE S, uint8_t* start, uint32_t len)//274a10
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_sample_address(0x%X,0x%X,%u)\n", S, start, len);
	SetSampleAddress_A3A30(S, start, len);
	--ailIndent_181C04;
}

//----- (00093AB0) --------------------------------------------------------
void AilSetSampleType_93AB0(HSAMPLE S, int32_t channels, uint32_t byteSampleType)//274ab0
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_sample_type(0x%X,%d,%u)\n", S, channels, byteSampleType);
	SetSampleType_A3A70(S, channels, byteSampleType);
	--ailIndent_181C04;
}

//----- (00093B50) --------------------------------------------------------
void AilStartSample_93B50(HSAMPLE S)//274b50
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_start_sample(0x%X)\n", S);
	ApiAilStartSample_A3CB0(S);
	--ailIndent_181C04;
}

int AilRegisterTimer_92600(uint32_t(*callback)(uint32_t))
{
	unsigned int i; // [esp+0h] [ebp-10h]
	unsigned int j; // [esp+0h] [ebp-10h]
	bool v4; // [esp+4h] [ebp-Ch]
	unsigned int v5; // [esp+Ch] [ebp-4h]

	++ailIndent_181C04;
	v4 = ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0();
	if (v4)
		dbgfprintf(ailDebufFile_181BF0, "AIL_register_timer(0x%X)\n", callback);
	v5 = RegisterTimer_A16AE(callback);

	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (i = 0; i < 0xE; ++i)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (j = 1; j < ailIndent_181C04; ++j)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = %u\n", v5);
	}
	--ailIndent_181C04;
	return v5;
}

int RegisterTimer_A16AE(uint32_t(*callback)(uint32_t))
{
	unsigned int timerIdx; // eax
	unsigned int v2; // ST00_4

	AilLock_91BD0();
	timerIdx = 0;
	while (*(int*)((char*)Timers_E3E9C + timerIdx))
	{
		timerIdx += 4;
		if (timerIdx >= 60)
		{
			timerIdx = -1;
			goto LABEL_6;
		}
	}
	*(int*)((char*)Timers_E3E9C + timerIdx) = 1;
	//*(int*)((char*)Timers_E3E9C + timerIdx) = callback;
	SOUND_RegisterTimer(timerIdx, callback);
LABEL_6:
	v2 = timerIdx;
	AilUnlock_91BF0();
	return v2;
}

void AilSetTimerFrequency_92930(int timerIdx, unsigned long hertz)//273930
{
	bool v2; // [esp+0h] [ebp-4h]

	++ailIndent_181C04;
	v2 = ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0();
	if (v2)
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_timer_frequency(%u,%u)\n", timerIdx, hertz);
	AilSetTimerPeriod_A1840(timerIdx, hertz);
	--ailIndent_181C04;
}

void AilSetTimerPeriod_A1840(int timerIdx, unsigned long hertz)
{
	AilLock_91BD0();
	AilSetTimerPeriod_92890(timerIdx, MicrosecondsPerSecond_F4240 / hertz);
	AilUnlock_91BF0();
}

void AilSetTimerPeriod_92890(int timerIdx, unsigned long microseconds)
{
	bool v2; // [esp+0h] [ebp-4h]

	++ailIndent_181C04;
	v2 = ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0();
	if (v2)
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_timer_period(0x%X)\n", timerIdx, microseconds);
	SetTimerPeriod_A1810(timerIdx, microseconds);
	--ailIndent_181C04;
}

void SetTimerPeriod_A1810(int timerIdx, unsigned long microseconds)
{
	AilLock_91BD0();
	*(int*)((char*)TimerPeriodsMicroSeconds_E3F1C + timerIdx) = microseconds;
	*(int*)((char*)TimerPeriods_E3EDC + timerIdx) = 0;
	UpdateTimerPeriod_A108F();
	SOUND_SetTimerPeriod(timerIdx, microseconds);
	AilUnlock_91BF0();
}

void AilStartTimer_92BA0(int timerIdx)
{
	bool v1; // [esp+0h] [ebp-4h]

	++ailIndent_181C04;
	v1 = ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0();
	if (v1)
		dbgfprintf(ailDebufFile_181BF0, "AIL_start_timer(0x%X)\n", timerIdx);
	StartTimer_A1768(timerIdx);
	--ailIndent_181C04;
}

void StartTimer_A1768(int timerIdx)
{
	AilLock_91BD0();
	if (timerIdx != -1 && *(int*)((char*)Timers_E3E9C + timerIdx) == 1)
		*(int*)((char*)Timers_E3E9C + timerIdx) = 2;
	SOUND_StartTimer(timerIdx);
	AilUnlock_91BF0();
}

void AilReleaseTimer_92DC0(int timerIdx)
{
	bool v1; // [esp+0h] [ebp-4h]

	++ailIndent_181C04;
	v1 = ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0();
	if (v1)
		dbgfprintf(ailDebufFile_181BF0, "AIL_release_timer_handle(%u)\n", timerIdx);
	ReleaseTimer_A171D(timerIdx);
	--ailIndent_181C04;
}

void ReleaseTimer_A171D(int timerIdx)
{
	AilLock_91BD0();
	if (timerIdx != -1)
		*(int*)((char*)Timers_E3E9C + timerIdx) = 0;
	SOUND_StopTimer(timerIdx);
	AilUnlock_91BF0();
}

//----- (00093D00) --------------------------------------------------------
void AilEndSample_93D00(HSAMPLE S)//274d00
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_end_sample(0x%X)\n", S);
	ApiAilEndSample_A3DA0(S);
	--ailIndent_181C04;
}

//----- (00093D90) --------------------------------------------------------
void AilSetSamplePlaybackRate_93D90(HSAMPLE S, int32_t playback_rate)//274d90
{
	--ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_sample_playback_rate(0x%X,%d)\n", S, playback_rate);
	SetSamplePlaybackRate_A3AF0(S, playback_rate);
	--ailIndent_181C04;
}

//----- (00093E30) --------------------------------------------------------
void AilSetSampleVolume_93E30(HSAMPLE S, int32_t volume)//274e30
{
	SOUND_set_sample_volume(S, volume);
}

//----- (00093ED0) --------------------------------------------------------
void AilSetSampleVolumePan_93ED0(HSAMPLE S, int32_t volume)//274ed0
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_sample_pan(0x%X,%d)\n", S, volume);
	SetSampleVolumePan_A3BB0(S, volume);
	++ailIndent_181C04;
}

//----- (00093F70) --------------------------------------------------------
void AilSetSampleLoopCount_93F70(HSAMPLE S, int loop_count) //274f70
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_sample_loop_count(0x%X,%d)\n", S, loop_count);
	SetSampleLoopCount_A3C90(S, loop_count);
	--ailIndent_181C04;
}

//----- (00094010) --------------------------------------------------------
uint32_t AilSampleStatus_94010(HSAMPLE S)
{
	return SOUND_sample_status(S);
}

void AilDigitalMasterVolume_94650(int master_volume)
{
	SOUND_set_master_volume(master_volume);
}

//----- (00094650) --------------------------------------------------------
void AilSetDigitalMasterVolumeOrig_94650(HDIGDRIVER driver, int master_volume)//AIL_set_digital_master_volume
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_digital_master_volume(0x%X,%d)\n", driver, master_volume);
	SetDigitalMasterVolume_A3F70(driver, master_volume);
	--ailIndent_181C04;
}

//----- (00095140) --------------------------------------------------------
EOS_callback_type AilRegisterEosCallback_95140(HSAMPLE S, EOS_callback_type EOS)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_register_EOS_callback(0x%X,0x%X)\n", S, EOS);
	EOS_callback_type result = RegisterEosCallback_A3EB0(S, EOS);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = 0x%X\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (000953E0) --------------------------------------------------------
void AilSetSampleUserData_953E0(HSAMPLE S, int index, int value)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_sample_user_data(0x%X,%u,%d)\n", S, index, value);
	SetSampleUserData_A3F00(S, index, value);
	--ailIndent_181C04;
}

//----- (00095480) --------------------------------------------------------
int AilSampleUserData_95480(HSAMPLE S, int index)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_sample_user_data(0x%X,%u)\n", S, index);
	int result = SampleUserData_A3F30(S, index);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = %d\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00095710) --------------------------------------------------------
int32_t AilInstallMidiIni_95710(HMDIDRIVER* mdi, char* fileName)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_install_MDI_INI(0x%X)\n", mdi);
	int result = AilApiInstallMDIIni_A78F0(mdi, fileName);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = %d\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00095850) --------------------------------------------------------
HMDIDRIVER AilInstakkMidiDriverFile_95850(char* filename, IO_PARMS* IO)//276850
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_install_MDI_driver_file(%s,0x%X)\n", filename, IO);
	HMDIDRIVER result = AilApiInstallMDIIni_A77D0(filename, IO);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = 0x%X\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (000959A0) --------------------------------------------------------
int AilUninstallMidiDriver_959A0(HMDIDRIVER mdi)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_uninstall_MDI_driver(0x%X)\n", mdi);
	int result = AilApiUninstallMdiDriver_A7970(mdi);
	--ailIndent_181C04;
	return result;
}

//----- (00095A30) --------------------------------------------------------
HSEQUENCE AilAllocateSequenceHandle_95A30(HMDIDRIVER mdi)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_allocate_sequence_handle(0x%X)\n", mdi);
	HSEQUENCE result = AilApiAllocateSequenceHandle_A7B30(mdi);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = 0x%X\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00095C00) --------------------------------------------------------
int32_t AilInitSequence_95C00(HSEQUENCE hSequence, uint8_t* start, int32_t sequence_num, uint32_t track)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_init_sequence(0x%X,0x%X,%d)\n", hSequence, start, sequence_num);
	int result = AilApiInitMusicSequence_A7C20(hSequence, start, sequence_num, track);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = %d\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00095D50) --------------------------------------------------------
void AilStartSequence_95D50(HSEQUENCE hSequence, uint32_t track)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_start_sequence(0x%X)\n", hSequence);
	AilApiStartSequence_A8010(hSequence, track);
	--ailIndent_181C04;
}

//----- (00095DE0) --------------------------------------------------------
void AilStopSequence_95DE0(HSEQUENCE hSequence)//AIL_stop_sequence
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_stop_sequence(0x%X)\n", hSequence);
	AilApiStopSequence_A8050(hSequence);
	--ailIndent_181C04;
}

//----- (00095E70) --------------------------------------------------------
void AilResumeSequence_95E70(HSEQUENCE hSequence)//AIL_resume_sequence
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_resume_sequence(0x%X)\n", hSequence);
	AilApiResumeSequence_A8180(hSequence);
	--ailIndent_181C04;
}

//----- (00095F00) --------------------------------------------------------
void AilEndSequence_95F00(HSEQUENCE hSequence/*HSEQUENCE S*/)//AIL_end_sequence
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_end_sequence(0x%X)\n", hSequence);
	AilApiEndSequence_A8250(hSequence);
	--ailIndent_181C04;
}

//----- (00096030) --------------------------------------------------------
void AilSetSequenceVolume_96030(int32_t volume, int32_t  milliseconds)
{
	if (awe32Music)
	{
		AilAPISetSequenceVolume_A8360(m_hMusicSequence_180C78, volume, milliseconds);
		return;
	}
	SOUND_set_sequence_volume(volume, milliseconds);
}

//----- (00096170) --------------------------------------------------------
int AilSequenceStatus_96170(HSEQUENCE hSequence/*HSEQUENCE S*/)//AIL_sequence_status
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_sequence_status(0x%X)\n", hSequence);
	int result = AilApiSequenceStatus_A8410(hSequence);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = %u\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00096670) --------------------------------------------------------
void AilSetXMidiMasterVolume_96670(int32_t master_volume)
{
	if (awe32Music)
	{
		AilApiSetXMidiMasterVolume_A84D0(hMdiMusicDriver_180C7C, master_volume);
		return;
	}
	SOUND_set_sequence_volume(master_volume, 0);
}

//----- (000969A0) --------------------------------------------------------
int32_t AilMdiDriverType_969A0(HMDIDRIVER mdi)//AIL_MDI_driver_type
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_MDI_driver_type(0x%X)\n", mdi);
	int32_t result = AilApiMdiDriverType_A7990(mdi);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = %d\n", result);
	}
	return result;
}

//----- (00096AE0) --------------------------------------------------------
void AilSetGtlFilenamePrefix_96AE0(char* samplesPath)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_set_GTL_filename_prefix(%s)\n", samplesPath);
	AilApiSetGTLFilenamePrefix_A7AA0(samplesPath);
	--ailIndent_181C04;
}

//----- (00097330) --------------------------------------------------------
void AilSequencePosition_97330(HSEQUENCE hSequence, x_DWORD* beat, x_DWORD* measure)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_sequence_position(0x%X,0x%X,0x%X)\n", hSequence, beat, measure);
	GetSequenceBeatPosition_A8830(hSequence, beat, measure);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8))
	{
		if (!AilApiBackground_A16A2())
		{
			for (int i = 0; i < 14; i++)
				dbgfprintf(ailDebufFile_181BF0, " \0");
			for (int j = 1; j < ailIndent_181C04; j++)
				dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
			dbgfprintf(ailDebufFile_181BF0, "Result = %d:%d\n", *measure + 1, *beat + 1);
		}
	}
	--ailIndent_181C04;
}

//----- (00097480) --------------------------------------------------------
void AilBranchIndex_97480(HSEQUENCE hSequence, int marker)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_branch_index(0x%X,%u)\n", hSequence, marker);
	BranchToSequenceMarker_A8900(hSequence, marker);
	--ailIndent_181C04;
}

//----- (00097670) --------------------------------------------------------
void AilRegisterTriggerCallback_97670(HSEQUENCE hSequence, xCALLBACK callback)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_register_trigger_callback(0x%X,0x%X)\n", hSequence, callback);
	AilApiTriggerCallback_A8A20(hSequence, callback);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		//dbgfprintf(ailDebufFile_181BF0, "Result = 0x%X\n", result);
	}
	--ailIndent_181C04;
}

//----- (00097F90) --------------------------------------------------------
int AilLockChannel_97F90(MDI_DRIVER* mdi)
{
	--ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_lock_channel(0x%X)\n", mdi);
	int result = AilApiLockChannel_A8BF0(mdi);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = %d\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (000980D0) --------------------------------------------------------
void AilReleaseChannel_980D0(HMDIDRIVER mdi, int channel)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_release_channel(0x%X,%d)\n", mdi, channel);
	ReleaseMidiChannel_A8EA0(mdi, channel);
	--ailIndent_181C04;
}

//----- (00098170) --------------------------------------------------------
void AilMapSequenceChannel_98170(HSEQUENCE S, int seq_channel, int new_channel)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_map_sequence_channel(0x%X,%d,%d)\n", S, seq_channel, new_channel);
	MapSequenceChannel_A9080(S, seq_channel, new_channel);
	--ailIndent_181C04;
}

//----- (00098360) --------------------------------------------------------
void AilSendChannelVoiceMessage_98360(HMDIDRIVER mdi, HSEQUENCE hSequence, int32_t status, int32_t data_1, int32_t data_2)//AIL_send_channel_voice_message // 279360
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_send_channel_voice_message(0x%X,0x%X,0x%X,0x%X,0x%X)\n", mdi, hSequence, status, data_1, data_2);
	AilAPISendChannelVoiceMessage_A9140(mdi, hSequence, status, data_1, data_2);
	--ailIndent_181C04;
}

void EndAllSound_986E0()//2796e0
{
	EndMusic_99C90();
	EndSounds_99C10();
	if (midiInitialized_E39B8)
		RestoreMixerSettings_91420();
}

//----- (00098790) --------------------------------------------------------
void SetMusicVolume_98790(int milliseconds, int volume)//279790
{
	if (musicAble_E37FC && musicActive_E37FD && songCurrentlyPlaying_E3802 && volume <= 0x7Fu && AilSequenceStatus_96170(m_hMusicSequence_180C78) != 2)
		AilSetSequenceVolume_96030(volume, milliseconds);
}

//----- (00098AE9) --------------------------------------------------------
__int16 DecodeHuffmanSymbol_98AE9(__int16* a1, int a2)//279ae9
{
	int v2; // edx
	__int16* v3; // esi
	__int16* v4; // et0
	__int16 v5; // ax
	__int16* v6; // esi
	__int16 v7; // bx
	__int16 v8; // ax
	__int16 v9; // cx
	int v10; // esi
	__int16 result; // ax
	unsigned __int8 v12; // cl
	__int16 v13; // ax
	char v14; // cl

	//fix it
	v12 = 0;
	v14 = 0;
	//fix it

	v4 = a1;
	v2 = a2;
	v3 = v4;
	do
	{
		v5 = *v3;
		v6 = v3 + 1;
		v7 = bitBuffer_E3B4C & v5;
		v8 = *v6;
		v3 = v6 + 1;
	} while (v8 != v7);
	v9 = v3[30];
	v10 = v2;
	result = ReadBits_98B2C(HIBYTE(v9), v2);
	if (v12 >= 2u)
	{
		v13 = ReadBits_98B2C(v12 - 1, v10);
		result = (1 << v14) | v13;
	}
	return result;
}

//----- (00084300) --------------------------------------------------------
void ForgetSounds() { actualSoundBank_E37AD = -1; }

bool LoadSounds_84300(uint8_t soundBank)//265300
{
	FILE* file;
	long sizeOfFile;
	int16_t lastSoundBank[6];
	int32_t lastSoundBankPos;
	uint8_t soundQuality = 0;

	if (soundAble_E3798 && actualSoundBank_E37AD != soundBank)
	{
		if (soundActiveH_E2A14)
			EndSample_8D8F0();

		std::string soundPath = GetSubDirectoryFile(cdFolder.c_str(), "SOUND", "SOUND.DAT");
		file = DlcMovieSound();
		if (!file)
			file = DataFileIO::CreateOrOpenFile(soundPath.c_str(), 512);
		
		if (file != NULL)
		{
			DataFileIO::Seek(file, 0, 2);
			sizeOfFile = myftell(file);
			DataFileIO::Seek(file, sizeOfFile - 4, 0);
			DataFileIO::Read(file, (uint8_t*)&lastSoundBankPos, 4);
			DataFileIO::Seek(file, lastSoundBankPos, 0);
			DataFileIO::Read(file, (uint8_t*)lastSoundBank, 12);
			switch (SoundNumber_E37B6)
			{
				case 800:
					soundQuality = 5;//800
					break;
				case 811:
					soundQuality = 4;//811
					break;
				case 822:
					soundQuality = 3;//822
					break;
				case 1611:
					soundQuality = 2;//1611
					break;
				case 1622:
					soundQuality = 1;//1622
					break;
				case 1644:
					soundQuality = 0;//1644
					break;
			}
			if ((soundBank + 1) > lastSoundBank[soundQuality])
			{
				DataFileIO::Close(file);
				return true;
			}
			DataFileIO::Seek(file, 96 * soundBank, 1);//seek to finded sound
			if (!ReadAndDecompressSound(file, soundQuality))
			{
				DataFileIO::Close(file);
				return true;
			}
			actualSoundBank_E37AD = soundBank;
			DataFileIO::Close(file);
		}
	}
	return false;
}

//----- (000844A0) --------------------------------------------------------
void LoadSoundDataFromBuffer_844A0(uint16_t count)//2654a0
{
	int index = MaxLoadedWavIndex_180B50;
	if (soundIndex_E37A0 && soundBuffer1_E37A8)
	{
		for (index = 0; index < count; index++)
		{
#ifdef x32_BIT_ENVIRONMENT
			soundIndex_E37A0->soundBank_8.wavs_10[index].wavData_18 = reinterpret_cast<uint32_t>(soundIndex_E37A0->soundBank_8.wavs_10[index].wavData_18) + soundBuffer1_E37A8;
#endif //x32_BIT_ENVIRONMENT
#ifdef x64_BIT_ENVIRONMENT
			soundIndex_E37A0->soundBank_8.wavs_10[index].wavData_18 = reinterpret_cast<uint64_t>(soundIndex_E37A0->soundBank_8.wavs_10[index].wavData_18) + soundBuffer1_E37A8;
#endif //x64_BIT_ENVIRONMENT
		}
	}
	MaxLoadedWavIndex_180B50 = index;
}

//----- (000844F0) --------------------------------------------------------
bool ReadAndDecompressSound(FILE* file, uint8_t soundIndex2)//2654f0
{
	type_v8 soundBank2[6];
	
	shadow_type_E37A0_sound_buffer2* shadow_str_E37A0_sound_buffer2=0;//64x fix

	myftell(file);
	//3550d8
	DataFileIO::Read(file, (uint8_t*)soundBank2, 96);
	if (soundBank2[soundIndex2].dataOffset_4 == -1)
		return false;

	if (soundActiveH_E2A14 && soundBank2[soundIndex2].size_12 + 256 > soundBufferLen_E2A18) // port: the bank of a DLC movie can be bigger than the first one
	{
		FreeMem_83E80(soundBuffer1_E37A8);
		soundBufferLen_E2A18 = soundBank2[soundIndex2].size_12 + 256;
		soundBuffer1_E37A8 = (uint8_t*)Malloc_83CD0(soundBufferLen_E2A18);
	}
	if (!soundActiveH_E2A14)
	{
		soundBuffer1_E37A8 = (uint8_t*)Malloc_83CD0(soundBank2[soundIndex2].size_12 + 256);
		soundIndex_E37A0 = (type_E37A0_sound_buffer2*)Malloc_83CD0(sizeof(type_E37A0_sound_buffer2));
		soundActiveL_E2A14 = 1;
		if (!soundBuffer1_E37A8 || !soundIndex_E37A0)
		{
			FreeMem_83E80(soundBuffer1_E37A8);
			FreeMem_83E80((uint8_t*)soundIndex_E37A0);
			soundActiveL_E2A14 = 0;
			actualSoundBank_E37AD = -1;
			return false;
		}
		soundBufferLen_E2A18 = soundBank2[soundIndex2].size_12 + 256;
		soundActiveH_E2A14 = 1;
	}
	soundAble_E3798 = false;
	if (!soundBuffer1_E37A8 || !soundIndex_E37A0)
		return false;
	memset((void*)soundBuffer1_E37A8, 0, soundBufferLen_E2A18);

	//64xfix
	shadow_str_E37A0_sound_buffer2 = (shadow_type_E37A0_sound_buffer2*)Malloc_83CD0(sizeof(shadow_type_E37A0_sound_buffer2));
	if (!shadow_str_E37A0_sound_buffer2)
	{
		FreeMem_83E80((uint8_t*)shadow_str_E37A0_sound_buffer2);
		return false;
	}

	memset((void*)shadow_str_E37A0_sound_buffer2, 0, sizeof(shadow_type_E37A0_sound_buffer2));
	numOfLoadedSounds_E37A4 = (soundBank2[soundIndex2].sizeBytes_8) / sizeof(shadow_sub2type_E37A0_sound_buffer2);
	DataFileIO::Seek(file, soundBank2[soundIndex2].dataOffset_4, 0);
	DataFileIO::Read(file, soundBuffer1_E37A8, 8);
	if (soundBuffer1_E37A8[0] != 'R' || soundBuffer1_E37A8[1] != 'N' || soundBuffer1_E37A8[2] != 'C')
	{
		DataFileIO::Read(file, (soundBuffer1_E37A8 + 8), soundBank2[soundIndex2].size_12 - 8);
	}
	else
	{
		DataFileIO::Read(file, (soundBuffer1_E37A8 + 8), soundBuffer1_E37A8[7] + ((soundBuffer1_E37A8[6] + ((soundBuffer1_E37A8[5] + (soundBuffer1_E37A8[4] << 8)) << 8)) << 8) - 8);
		DataFileRNC::Decompress(soundBuffer1_E37A8, soundBuffer1_E37A8);
	}
	DataFileIO::Seek(file, soundBank2[soundIndex2].headerOffset_0, 0);
	DataFileIO::Read(file, (uint8_t*)shadow_str_E37A0_sound_buffer2, 8);
	if (shadow_str_E37A0_sound_buffer2->byte_0 != 'R' || shadow_str_E37A0_sound_buffer2->byte_1 != 'N' || shadow_str_E37A0_sound_buffer2->byte_2 != 'C')//R N C
	{
		DataFileIO::Read(file, (uint8_t*)&shadow_str_E37A0_sound_buffer2->str_8, soundBank2[soundIndex2].sizeBytes_8 - 8);
	}
	else
	{
		DataFileIO::Read(file, (uint8_t*)&shadow_str_E37A0_sound_buffer2->str_8, shadow_str_E37A0_sound_buffer2->byte_7 + ((shadow_str_E37A0_sound_buffer2->byte_6 + ((shadow_str_E37A0_sound_buffer2->byte_5 + (shadow_str_E37A0_sound_buffer2->byte_4 << 8)) << 8)) << 8) - 8);
		DataFileRNC::Decompress((uint8_t*)shadow_str_E37A0_sound_buffer2, (uint8_t*)shadow_str_E37A0_sound_buffer2);
	}
	soundIndex_E37A0->byte_0 = shadow_str_E37A0_sound_buffer2->byte_0;
	soundIndex_E37A0->byte_1 = shadow_str_E37A0_sound_buffer2->byte_1;
	soundIndex_E37A0->byte_2 = shadow_str_E37A0_sound_buffer2->byte_2;
	soundIndex_E37A0->byte_3 = shadow_str_E37A0_sound_buffer2->byte_3;
	soundIndex_E37A0->byte_4 = shadow_str_E37A0_sound_buffer2->byte_4;
	soundIndex_E37A0->byte_5 = shadow_str_E37A0_sound_buffer2->byte_5;
	soundIndex_E37A0->byte_6 = shadow_str_E37A0_sound_buffer2->byte_6;
	soundIndex_E37A0->byte_7 = shadow_str_E37A0_sound_buffer2->byte_7;

	// Add null wavs in first index
	soundIndex_E37A0->soundBank_8.wavs_10[0].wavData_18 = NULL;
	for (int j = 0; j < 4; j++)
		soundIndex_E37A0->soundBank_8.wavs_10[0].stub_22[j] = 0;

	soundIndex_E37A0->soundBank_8.wavs_10[0].wavSize_26 = 0;
	soundIndex_E37A0->soundBank_8.wavs_10[0].word_30 = 0;

	for (int j = 0; j < 18; j++)
		soundIndex_E37A0->soundBank_8.wavs_10[0].filename_0[j] = 0;

	for (int i = 0; i < 95; i++)
	{
		soundIndex_E37A0->soundBank_8.wavs_10[i+1].wavData_18 = (uint8_t*)shadow_str_E37A0_sound_buffer2->str_8.wavs_10[i].wavData_18;
		for (int j = 0; j < 4; j++)
		{
			soundIndex_E37A0->soundBank_8.wavs_10[i+1].stub_22[j] = shadow_str_E37A0_sound_buffer2->str_8.wavs_10[i].stub_22[j];
		}

		soundIndex_E37A0->soundBank_8.wavs_10[i+1].wavSize_26 = shadow_str_E37A0_sound_buffer2->str_8.wavs_10[i].wavSize_26;
		soundIndex_E37A0->soundBank_8.wavs_10[i+1].word_30 = shadow_str_E37A0_sound_buffer2->str_8.wavs_10[i].word_30;
		for (int j = 0; j < 18; j++)
		{
			soundIndex_E37A0->soundBank_8.wavs_10[i+1].filename_0[j] = shadow_str_E37A0_sound_buffer2->str_8.wavs_10[i].filename_0[j];
		}
	}

	FreeMem_83E80((uint8_t*)shadow_str_E37A0_sound_buffer2);
	//64xfix

	LoadSoundDataFromBuffer_844A0(numOfLoadedSounds_E37A4);
	soundAble_E3798 = true;
	return true;
}

//----- (0009E3A0) --------------------------------------------------------
bool AilApiReadIni_9E3A0(AIL_INI* INI, char* filename)//27f3a0
{
	bool result;
	memset(INI->device_name, 0, 280);
	memset(&INI->IO, -1, 24);

	//fix
	if (!strcmp(filename + strlen(filename) - strlen("DIG.INI"), "DIG.INI"))
	{
		strcpy(INI->device_name, "Creative Labs Sound Blaster 16 or AWE32");
		strcpy(INI->driver_name, "SB16.DIG");
		std::string driver_path = GetSubDirectoryFile(cdFolder.c_str(), "SOUND", "SB16.DIG");
		sprintf(INI->driver_path, "%s", driver_path.c_str());
		INI->IO.IO = StrToInt("220h", 16);
		INI->IO.IRQ = StrToInt("-1", 10);
		INI->IO.DMA_8_bit = StrToInt("-1", 10);
		INI->IO.DMA_16_bit = StrToInt("-1", 10);
	}
	if (!strcmp(filename + strlen(filename) - strlen("MDI.INI"), "MDI.INI") && awe32Music)
	{
		strcpy(INI->device_name, "Creative Labs Sound Blaster AWE32");
		strcpy(INI->driver_name, "SBAWE32.MDI");
		std::string driver_path = GetSubDirectoryFile(cdFolder.c_str(), "SOUND", "SBAWE32.MDI");
		sprintf(INI->driver_path, "%s", driver_path.c_str());
		INI->IO.IO = StrToInt((char*)"220h", 16);
		INI->IO.IRQ = StrToInt((char*)"-1", 10);
		INI->IO.DMA_8_bit = StrToInt((char*)"-1", 10);
		INI->IO.DMA_16_bit = StrToInt((char*)"-1", 10);
	}
	else if (!strcmp(filename + strlen(filename) - strlen("MDI.INI"), "MDI.INI"))
	{
		strcpy(INI->device_name, "Creative Labs Sound Blaster(TM) 16");
		strcpy(INI->driver_name, "SBPRO2.MDI");
		std::string driver_path = GetSubDirectoryFile(cdFolder.c_str(), "SOUND", "SBPRO2.MDI");
		sprintf(INI->driver_path, "%s", driver_path.c_str());
		INI->IO.IO = StrToInt((char*)"220h", 16);
		INI->IO.IRQ = StrToInt((char*)"-1", 10);
		INI->IO.DMA_8_bit = StrToInt((char*)"-1", 10);
		INI->IO.DMA_16_bit = StrToInt((char*)"-1", 10);

	}
	//fix

	if (strlen(INI->device_name))
	{
		result = true;
	}
	else
	{
		qmemcpy(textBuffer_181C90, (void*)"Corrupted .INI file\n", 21);
		result = false;
	}
	return result;
}

//----- (0009E6E0) --------------------------------------------------------
void AilSetPreference_9E6E0(uint32_t number, int32_t value)
{
	preference_181DAC[number] = value;
}

//----- (0009E720) --------------------------------------------------------
AIL_DRIVER* AilApiInstallDriver_9E720(uint8_t* driver_image, int32_t n_bytes)//27f720
{
	AIL_DRIVER* result;
	unsigned int i;
	AIL_DRIVER* ailDriver;

	ailDriver = (AIL_DRIVER*)malloc(sizeof(AIL_DRIVER));
	if (ailDriver)
	{
		ailDriver->size_3 = n_bytes;
		if (AllocMem_9D4D0((n_bytes + 15) >> 4, &ailDriver->buf_2, &ailDriver->seg_0, &ailDriver->sel_1))
		{
			memmove((void*)ailDriver->buf_2, (const void*)driver_image, n_bytes);
			//fix it - make buf reader
			ailDriver->VHDR_4 = (VDI_HDR*)ailDriver->buf_2;
			if (!_strnicmp((const char*)ailDriver->VHDR_4->ID_8, "AIL3DIG", 7))
			{
				ailDriver->type_5 = 0;
			}
			else
			{
				if (_strnicmp((char*)ailDriver->VHDR_4->ID_8, "AIL3MDI", 7))
				{
					qmemcpy(textBuffer_181C90, (void*)"Invalid driver type\n", 21);
					FreeMem_9D560(ailDriver->buf_2);
					FreeMem_9D490(ailDriver, 44);
					return 0;
				}
				ailDriver->type_5 = 1;
			}
			for (i = 0; i < 16; i++)
			{
				if (!ailDrivers_181C50[i])
				{
					ailDrivers_181C50[i] = ailDriver;
					ailDriver->VHDR_4->VDI_HDR_var50 = i;
					break;
				}
			}
			if (i != 16)
			{
				ailDriver->VHDR_4->VDI_HDR_var48 = 0;
				ailDriver->initialized_6 = 0;
				ailDriver->PM_ISR_7 = -1;
				ailDriver->VHDR_4->VDI_HDR_var54_prev_ISR = AilGetRealVect_91C10(102);//save old vector
				AilSetRealVect_91D50(102, ailDriver->VHDR_4->VDI_HDR_var52_this_ISR);//set new vector
				ailDriver->destructor_9 = nullptr;
				ailDriver->descriptor_10 = nullptr;
				AilCallDriver_91F70(ailDriver, 768, nullptr, nullptr);
				if (ailDriver->VHDR_4->VDI_HDR_var46 > 0)
				{
					ailDriver->server_8 = 1;
					//ailDriver->server_8 = AilRegisterTimer_92600(AilMdiTimerCallback_9E250);
					if (ailDriver->server_8 == -1)
					{
						qmemcpy(textBuffer_181C90, (void*)"Out of timer handles\n", 22);
						AilSetRealVect_91D50(102, ailDriver->VHDR_4->VDI_HDR_var54_prev_ISR);
						FreeMem_9D560((uint8_t*)ailDriver->buf_2);
						FreeMem_9D490(ailDriver, 44);
						return 0;
					}
				}
				else
				{
					ailDriver->server_8 = -1;
				}
				return ailDriver;
			}
			qmemcpy(textBuffer_181C90, (void*)"Out of driver handles\n", 23);
			FreeMem_9D560((uint8_t*)ailDriver->buf_2);
			FreeMem_9D490(ailDriver, 44);
			result = 0;
		}
		else
		{
			qmemcpy(textBuffer_181C90, (void*)"Insufficient low memory\n", 25);
			FreeMem_9D490(ailDriver, 44);
			result = 0;
		}
	}
	else
	{
		strcpy(textBuffer_181C90, "Insufficient memory for driver descriptor\n");
		result = 0;
	}
	return result;
}

//----- (0009EA60) --------------------------------------------------------
int AilApiUninstallDriver_9EA60(AIL_DRIVER* ailDriver)
{
	if (ailDriver->server_8 != -1)
		AilReleaseTimer_92DC0(ailDriver->server_8);
	if (ailDriver->initialized_6)
	{
		if (ailDriver->PM_ISR_7 != -1)
			AilRestoreUSE16ISR_91E90(ailDriver->PM_ISR_7);
		AilCallDriver_91F70(ailDriver, 774, nullptr, nullptr);
	}
	AilSetRealVect_91D50(102, ailDriver->VHDR_4->VDI_HDR_var54_prev_ISR);
	FreeMem_9D560(ailDriver->buf_2);
	int result = FreeMem_9D490(ailDriver, 44);
	for (int i = 0; i < 16; i++)
	{
		if (ailDrivers_181C50[i] == ailDriver)
			ailDrivers_181C50[i] = nullptr;
		result = i;
	}
	return result;
}

//----- (0009EB60) --------------------------------------------------------
IO_PARMS* AilApiGetIoEnvironment_9EB60(AIL_DRIVER* drvr)
{
	return &ioParms_181DF8;
}

//----- (0009EC30) --------------------------------------------------------
void SetDefaultAilPreferences_9EC30()
{
	AilSetPreference_91A80(0, 200);
	AilSetPreference_91A80(1, 1);
	AilSetPreference_91A80(2, 0x8000);
	AilSetPreference_91A80(3, 100);
	AilSetPreference_91A80(4, 16);
	AilSetPreference_91A80(5, 100);
	AilSetPreference_91A80(6, 655);
	AilSetPreference_91A80(7, 0);
	AilSetPreference_91A80(8, 0);
	AilSetPreference_91A80(9, 1);
	AilSetPreference_91A80(10, 0);
	AilSetPreference_91A80(11, 120);
	AilSetPreference_91A80(12, 8);
	AilSetPreference_91A80(13, 127);
	AilSetPreference_91A80(14, 1);
	AilSetPreference_91A80(15, 0);
	AilSetPreference_91A80(16, 2);
	AilSetPreference_91A80(17, 1);
	AilSetPreference_91A80(18, 1);
	for (int i = 0; i < 16; i++)
		ailDrivers_181C50[i] = nullptr;
	textBuffer_181C90[0] = 0;
	InitSoundTimers_A10F4();
}

//----- (0009ED70) --------------------------------------------------------
void UninstallDrivers_9ED70()
{
	for (int i = 15; i >= 0; i--)
	{
		AIL_DRIVER* ailDriver = ailDrivers_181C50[i];
		if (ailDriver)
			AilUninstallDriver_93160(ailDriver);
	}
	AilReleaseAllTimers_92E50();
	ShowPeripheryDebug_A11E2();
}

void AilReleaseAllTimers_92E50()
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_release_all_timers()\n");
	ReleaseAllTimers_A1744();
	--ailIndent_181C04;
}

void ReleaseAllTimers_A1744()
{
	int v0; // esi
	unsigned __int8 v1; // of

	AilLock_91BD0();
	v0 = 56;
	do
	{
		AilReleaseTimer_92DC0(v0);
		v1 = __OFSUB__(v0, 4);
		v0 -= 4;
	} while (!((v0 < 0) ^ v1));
	AilUnlock_91BF0();
}

//----- (0009EE70) --------------------------------------------------------
int PlayNextSampleCallback_9EE70()
{
	if (!sampleFinished_E3E45 && AilSampleUserData_95480(mainSample_181E10, sampleQueueIndex_E3E40) && (unsigned int)sampleQueueIndex_E3E40 < 8)
	{
		AilInitSample_93830(mainSample_181E10);
		AilRegisterEosCallback_95140(mainSample_181E10, PlayNextSampleCallback_9EE70);
		AilSetSampleFile_938C0(mainSample_181E10, soundIndex_E37A0->soundBank_8.wavs_10[AilSampleUserData_95480(mainSample_181E10, sampleQueueIndex_E3E40)].wavData_18, 1);
		sampleQueueIndex_E3E40++;
		AilStartSample_93B50(mainSample_181E10);
	}
	return 0;
}

//----- (0009F040) --------------------------------------------------------
void StopMainSample_9F040()
{
	if (useSampleData_E3E44)
	{
		sampleFinished_E3E45 = true;
		AilEndSample_93D00(mainSample_181E10);
		AilSetSampleUserData_953E0(mainSample_181E10, 0, 0);
		AilSetSampleUserData_953E0(mainSample_181E10, 1, 0);
		AilSetSampleUserData_953E0(mainSample_181E10, 2, 0);
		AilSetSampleUserData_953E0(mainSample_181E10, 3, 0);
		AilSetSampleUserData_953E0(mainSample_181E10, 4, 0);
		AilSetSampleUserData_953E0(mainSample_181E10, 5, 0);
		AilSetSampleUserData_953E0(mainSample_181E10, 6, 0);
		AilSetSampleUserData_953E0(mainSample_181E10, 7, 0);
	}
}

//----- (0009FA80) --------------------------------------------------------
void ResetAwe32_9FA80()//280a80
{
	if (musicAble_E37FC && !_stricmp(textBuffer_180BE0, "SBAWE32.MDI") && musicDriverType_180C84 == 'w')
	{
		Awe32ReleaseBank_9F6D0(hMdiMusicDriver_180C7C, 1);
		DpmiRealFree_9F170(awe32BankOffset_181E2C, awe32BankSegment_181E30);
		DpmiRealFree_9F170(awe32PresetsOffset_181E26, awe32PresetsSegment_181E2A);
		awe32Initialized_E3815 = 0;
	}
}

//----- (0009F280) --------------------------------------------------------
int Awe32GetDramSize_9F280(HMDIDRIVER hMdiDriver)//280280
{
	VDI_CALL regs = {};
	regs.BX = 0x10;
	AilCallDriver_91F70(hMdiDriver->drvr_0, 1286, &regs, &regs);
	if (regs.AX)
		return -1;
	return regs.CX << (regs.DX + 16);
}

//the parameter block of the AWE32 driver functions: count/bank, real mode segment of the data
static int16_t Awe32DriverCall(HMDIDRIVER hMdiDriver, int16_t function, unsigned __int16 selector, unsigned __int16 count, VDI_CALL* regs)
{
	if (!str_E3E54.par1 && !str_E3E54.par2)
	{
		signed __int64 block = DpmiRealMalloc_9F110(4);
		str_E3E54.par2 = WORD2(block);
		str_E3E54.par1 = block;
		if (!str_E3E54.par1 && !str_E3E54.par2)
			return -1;
	}
	uint8_t* params = SOUND_DosRealPointer(str_E3E54.par2, str_E3E54.par1);
	*(uint16_t*)&params[0] = count;
	*(uint16_t*)&params[2] = DpmiLockLinearMemory_9F220(selector);
	regs->BX = function;
	regs->CX = DpmiLockLinearMemory_9F220(str_E3E54.par2);
	regs->DX = 0;
	AilCallDriver_91F70(hMdiDriver->drvr_0, 1286, regs, regs);
	return regs->AX;
}

//----- (0009F2E0) --------------------------------------------------------
int Awe32GetBankSizes_9F2E0(HMDIDRIVER hMdiDriver, int  /*a2*/, unsigned __int16 a3, unsigned __int16 a4)//2802e0
{
	VDI_CALL regs = {};
	return Awe32DriverCall(hMdiDriver, 0x11, a3, a4, &regs);
}

//----- (0009F3D0) --------------------------------------------------------
__int64 Awe32LoadRequest_9F3D0(HMDIDRIVER hMdiDriver, int  /*a2*/, unsigned __int16 a3, unsigned __int16 a4)//2803d0
{
	VDI_CALL regs = {};
	if (Awe32DriverCall(hMdiDriver, 0x17, a3, a4, &regs))
		return 0;
	return __PAIR__((uint32_t)DpmiSegmentToDescriptor_9F1D0((uint16_t)regs.CX), (uint16_t)regs.DX);
}

//----- (0009F4F0) --------------------------------------------------------
int Awe32StreamSamples_9F4F0(HMDIDRIVER hMdiDriver, int  /*a2*/, unsigned __int16 a3, unsigned __int16 a4)//2804f0
{
	VDI_CALL regs = {};
	return Awe32DriverCall(hMdiDriver, 0x18, a3, a4, &regs);
}

//----- (0009F5E0) --------------------------------------------------------
int Awe32SetPresets_9F5E0(HMDIDRIVER hMdiDriver, int  /*a2*/, unsigned __int16 a3, unsigned __int16 a4)//2805e0
{
	VDI_CALL regs = {};
	return Awe32DriverCall(hMdiDriver, 0x19, a3, a4, &regs);
}

//----- (0009F6D0) --------------------------------------------------------
int Awe32ReleaseBank_9F6D0(HMDIDRIVER hMdiDriver, __int16 a2)//2806d0
{
	VDI_CALL regs = {};
	DpmiRealFree_9F170(str_E3E54.par1, str_E3E54.par2);
	str_E3E54.par2 = 0;
	str_E3E54.par1 = 0;
	regs.BX = 0x12;
	regs.CX = a2;
	AilCallDriver_91F70(hMdiDriver->drvr_0, 1286, &regs, &regs);
	return regs.AX;
}

//----- (0009F740) --------------------------------------------------------
void InitAWE32_9F740(char* textBullfrog)//280740
{
	if (!musicAble_E37FC || _stricmp(textBuffer_180BE0, "SBAWE32.MDI") || musicDriverType_180C84 != 'w')
		return;
	if (awe32Initialized_E3815 == 1)
	{
		ResetAwe32_9FA80();
		awe32Initialized_E3815 = 0;
	}
	//"sound//%s.sbk" of the game folder, the CD when the bank is not installed
	sprintf(printbuffer, "%s/sound//%s.sbk", gameDataPath.c_str(), textBullfrog);
	FILE* file = DataFileIO::CreateOrOpenFile(printbuffer, 512);
	if (file == nullptr)
	{
		sprintf(printbuffer, "%s/sound//%s.sbk", cdDataPath.c_str(), textBullfrog);
		file = DataFileIO::CreateOrOpenFile(printbuffer, 512);
	}
	if (file == nullptr)
		return;
	uint32_t length = DataFileIO::FileLengthBytes(file);
	signed __int64 block = DpmiRealMalloc_9F110(512);
	awe32BankSegment_181E30 = WORD2(block);
	awe32BankOffset_181E2C = block;
	if (!awe32BankOffset_181E2C && !awe32BankSegment_181E30)
		return;
	if (Awe32GetDramSize_9F280(hMdiMusicDriver_180C7C) == -1)
		return;
	uint8_t* buffer = SOUND_DosRealPointer(awe32BankSegment_181E30, awe32BankOffset_181E2C);
	*(uint32_t*)&buffer[0] = 0;
	*(uint32_t*)&buffer[4] = length;
	if (Awe32GetBankSizes_9F2E0(hMdiMusicDriver_180C7C, awe32BankOffset_181E2C, awe32BankSegment_181E30, 2))
		return;
	if (!DataFileIO::Read(file, buffer, 512))
		return;
	__int64 request = Awe32LoadRequest_9F3D0(hMdiMusicDriver_180C7C, awe32BankOffset_181E2C, awe32BankSegment_181E30, 1);
	type_str_32_16 v5x;
	v5x.par1 = (x_DWORD)request;
	v5x.par2 = WORD2(request);
	if (!v5x.par1 && !v5x.par2)
		return;
	uint8_t* info = SOUND_DosRealPointer(v5x.par2, v5x.par1);
	DataFileIO::Seek(file, *(uint32_t*)&info[2], 0);
	for (int i = 0; *(int16_t*)&info[0] > i; i++)
	{
		if (!DataFileIO::Read(file, buffer, 512))
			return;
		if (Awe32StreamSamples_9F4F0(hMdiMusicDriver_180C7C, awe32BankOffset_181E2C, awe32BankSegment_181E30, 1))
			return;
	}
	block = DpmiRealMalloc_9F110(*(uint32_t*)&info[10]);
	awe32PresetsSegment_181E2A = WORD2(block);
	awe32PresetsOffset_181E26 = block;
	if (!awe32PresetsOffset_181E26 && !awe32PresetsSegment_181E2A)
		return;
	DataFileIO::Seek(file, *(uint32_t*)&info[6], 0);
	if (!DataFileIO::Read(file, SOUND_DosRealPointer(awe32PresetsSegment_181E2A, awe32PresetsOffset_181E26), *(uint32_t*)&info[10]))
		return;
	if (Awe32SetPresets_9F5E0(hMdiMusicDriver_180C7C, awe32PresetsOffset_181E26, awe32PresetsSegment_181E2A, 1))
		return;
	awe32Initialized_E3815 = 1;
	DataFileIO::Close(file);
}

//----- (000A0EEC) --------------------------------------------------------
void AilApiLock_A0EEC()//281eec
{
	ailLockCount_E3FF2++;
}

//----- (000A0EF9) --------------------------------------------------------
void AilApiUnlock_A0EF9()//281ef9
{
	ailLockCount_E3FF2--;
}

//----- (000A102C) --------------------------------------------------------
char SetProgrammableIntervalTimerOrig_A102C(int a1)//28202c //fix
{
	if (CommandLineParams.DoShowDebugPerifery())ShowPerifery();

	unsigned int v1; // et0
	char result; // al
	unsigned int v3; // [esp-4h] [ebp-10h]
	void* retaddr; // [esp+10h] [ebp+4h]

	//fix it
	retaddr = 0;
	//fix it

	v1 = x__readeflags();
	v3 = v1;
	//_disable();
	//__outx_BYTE(0x43u, 0x36u);
	x_DWORD_E3FE6 = a1;
	//__outx_BYTE(0x40u, a1);
	result = BYTE1(a1);
	//__outx_BYTE(0x40u, BYTE1(a1));
	//_disable();
	if (BYTE1(retaddr) & 2)
		;//_enable();
	x__writeeflags(v3);
	return result;
}

//----- (000A105C) --------------------------------------------------------
char SetTimerPeriod_A105C(unsigned int a1)//28205c
{
	int v1; // eax

	v1 = 0;
	if (a1 < 0xD68D)
		v1 = 10000 * (unsigned __int64)a1 / 0x20BC;

	return SetProgrammableIntervalTimer_A102C(v1); //FIX IT
}

//Generates a tick on IRQ 0
char SetProgrammableIntervalTimer_A102C(int a1)
{
	if (CommandLineParams.DoShowDebugPerifery())ShowPerifery();

	uint32_t eflags; // et0
	char result; // al
	unsigned int v3; // [esp-4h] [ebp-10h]
	void* retaddr = nullptr; // [esp+10h] [ebp+4h]

	//eflags = __readeflags();
	//v3 = eflags;
	// Port 0x43u Mode/Command register (write only, a read is ignored)
	// 0x36: 0011 0110
	// 0 = Binary mode
	// 011 = Mode 3 (square wave generator)
	// 11 = Access mode: lobyte/hibyte
	// 00 = Channel 0
	//__outbyte(0x43u, 0x36u);
	x_DWORD_E3FE6 = a1;

	//Set Channel 0 (IRQ0) Reload Value:
	// Channel 0 data port (read/write) low byte
	//__outbyte(0x40u, a1);
	result = BYTE1(a1);
	// Channel 0 data port (read/write) High byte
	//__outbyte(0x40u, BYTE1(a1));
	//_disable();
	//if (BYTE1(retaddr) & 2)
		//_enable();
	//__writeeflags(v3);
	return result;
}

//----- (000A108F) --------------------------------------------------------
void UpdateTimerPeriod_A108F()//28208f
{
	unsigned int v0; // ecx
	unsigned int v1; // edi

	AilLock_91BD0();
	v0 = -1;
	v1 = 0;
	do
	{
		if (Timers_E3E9C[v1] && TimerPeriodsMicroSeconds_E3F1C[v1] < v0)
			v0 = TimerPeriodsMicroSeconds_E3F1C[v1];
		v1++;
	} while (v1 < 16);
	if (v0 != timerPeriod_E3FEA)
	{
		timerPeriod_E3FEA = v0;
		SetTimerPeriod_A105C(v0);
		memset(TimerPeriods_E3EDC, 0, 64);
	}
	AilUnlock_91BF0();
}

//----- (000A10F4) --------------------------------------------------------
void InitSoundTimers_A10F4()//2820f4
{
	if (CommandLineParams.DoShowDebugPerifery())ShowPerifery();

	unsigned __int16 v1 = 0;

	ailInBackground_E3FEE = 0;
	ailLockCount_E3FF2 = 0;
	timerPeriod_E3FEA = -1;
	isr_E3FF8 = -1;

	//Clear all arrays
	memset(Timers_E3E9C, 0, sizeof(int) * 16);
	memset(TimerPeriods_E3EDC, 0, sizeof(int) * 16);
	memset(TimerPeriodsMicroSeconds_E3F1C, 0, sizeof(int) * 16);
	memset(x_DWORD_E3F5C, 0, sizeof(int) * 16);

	x_DWORD_E3FDC = 8;
	x_DWORD_E3FE2 = v1;
	Timers_E3E9C[15] = 2;
}

//----- (000A11E2) --------------------------------------------------------
void ShowPeripheryDebug_A11E2()//2821e2
{
	if (CommandLineParams.DoShowDebugPerifery())ShowPerifery();
}

//----- (000A121D) --------------------------------------------------------
uint16_t AilApiGetRealVect_A121D(uint32_t vectnum)//28221d
{
	if (CommandLineParams.DoShowDebugPerifery())ShowPerifery();
	return ac_get_real_vect(vectnum);
}

//----- (000A1249) --------------------------------------------------------
void AilApiSetRealVect_A1249(uint32_t vectnum, uint16_t real_ptr)//282249
{
	if (CommandLineParams.DoShowDebugPerifery())ShowPerifery();
	ac_set_real_vect(vectnum, real_ptr);
}

//----- (000A14DB) --------------------------------------------------------
void AilApiRestoreUSE16IISR_A14DB(int isr)//2824db
{
	if (CommandLineParams.DoShowDebugPerifery())ShowPerifery();
	if (isr != -1 && isr == isr_E3FF8)
	{
		isr_E3FF8 = -1;
	}
}

//----- (000A1520) --------------------------------------------------------
unsigned int GetCallerEflags_A1520()//282520
{
	return x__getcallerseflags();
}

//----- (000A1524) --------------------------------------------------------
void SetEflags_A1524(unsigned int a1)//282524
{
	void* retaddr = nullptr;
	if (BYTE1(retaddr) & 2)
		;
	x__writeeflags(a1);
}

//----- (000A158B) --------------------------------------------------------
int32_t AilApiCallDriver_A158B(AIL_DRIVER* drvr, int32_t fn, VDI_CALL* in, VDI_CALL* out)//28258b
{
	if (CommandLineParams.DoShowDebugPerifery())ShowPerifery();
	return ac_sound_call_driver(drvr, fn, out);
}

//----- (000A1665) --------------------------------------------------------
void AilApiDelay_A1665(int delay)//282665
{
	if (CommandLineParams.DoShowDebugPerifery())ShowPerifery();

	mydelay(delay);
}

//----- (000A16A2) --------------------------------------------------------
int AilApiBackground_A16A2()//2826a2
{
	return ailInBackground_E3FEE;
}

//----- (000A1798) --------------------------------------------------------
void DelayLoop_A1798()//282798
{
	int v0; // esi
	unsigned __int8 v1; // of

	AilLock_91BD0();
	v0 = 56;
	do
	{
		v1 = __OFSUB__(v0, 4);
		v0 -= 4;
	} while (!((v0 < 0) ^ v1));
	AilUnlock_91BF0();
}

//----- (000A2070) --------------------------------------------------------
void StartDigitalPlayback_A2070(HDIGDRIVER a1)//283070
{
	VDI_CALL v2;

	if (!a1->playing_21)
	{
		AilCallDriver_91F70(a1->drvr_0, 1025, &v2, nullptr);
		a1->playing_21 = 1;
	}
}

//----- (000A20D0) --------------------------------------------------------
void StopDigitalPlayback_A20D0(HDIGDRIVER a1)//2830d0
{
	if (a1->playing_21)
	{
		AilCallDriver_91F70(a1->drvr_0, 1026, nullptr, nullptr);
		a1->playing_21 = 0;
	}
}

//----- (000A2110) --------------------------------------------------------
void InitSampleVolume_A2110(HSAMPLE S)//283110
{
	int index1;
	int index2;
	int rightPan;
	int leftPan;
	int volumeA;

	if (S->volume_16 <= 127)
	{
		if (S->volume_16 < 0)
			S->volume_16 = 0;
	}
	else
	{
		S->volume_16 = 127;
	}
	if (S->pan_17 <= 127)
	{
		if (S->pan_17 < 0)
			S->pan_17 = 0;
	}
	else
	{
		S->pan_17 = 127;
	}
	volumeA = S->sam_var[26] * S->pan_17 / 127;
	if (volumeA < 0)
		volumeA = 0;
	if (volumeA > 127)
		volumeA = 127;
	if (S->format_13 != 1 && S->format_13 != 3)
	{//set volume table
		if (volumeA)
			volumeA++;
		if (S->sam_var[6] != 2
			&& S->sam_var[6] != 3
			&& (S->sam_var[6] && S->sam_var[6] != 1 || S->format_13 != 2 && S->format_13 != 3))
		{
			index1 = 0;
			if (S->flags_14 & 1)
			{
				for (int i = 0; i < 32768; i += 256)
				{
					S->vol_scale_18[0][index1] = volumeA * i >> 7;
					index1++;
				}
				for (int i = -32768; i < 0; i += 256)
				{
					S->vol_scale_18[0][index1] = volumeA * i >> 7;
					index1++;
				}
			}
			else
			{
				for (int i = -32768; i < 32768; i += 256)
				{
					S->vol_scale_18[0][index1] = volumeA * i >> 7;
					index1++;
				}
			}
		}
		else
		{
			index2 = 0;
			leftPan = panTable_E4A0C[127 - S->pan_17];
			rightPan = panTable_E4A0C[S->pan_17];
			if (S->flags_14 & 1)
			{
				for (int i = 0; i < 32768; i += 256)
				{
					S->vol_scale_18[0][index2] = leftPan * (volumeA * i >> 7) >> 7;
					S->vol_scale_18[1][index2] = rightPan * (volumeA * i >> 7) >> 7;
					index2++;
				}
				for (int i = -32768; i < 0; i += 256)
				{
					S->vol_scale_18[0][index2] = leftPan * (volumeA * i >> 7) >> 7;
					S->vol_scale_18[1][index2] = rightPan * (volumeA * i >> 7) >> 7;
					index2++;
				}
			}
			else
			{
				for (int i = -32768; i < 32768; i += 256)
				{
					S->vol_scale_18[0][index2] = leftPan * (volumeA * i >> 7) >> 7;
					S->vol_scale_18[1][index2] = rightPan * (volumeA * i >> 7) >> 7;;
					index2++;
				}
			}
		}
	}
	else
	{//set fix volume
		S->vol_scale_18[0][0] = volumeA * panTable_E4A0C[127 - S->pan_17] / 127;
		S->sam_var[274] = volumeA * panTable_E4A0C[S->pan_17] / 127;
	}
}

//----- (000A2650) --------------------------------------------------------
bool SetDigitalHardwareFormat_A2650(HDIGDRIVER digDriver)//283650
{
	unsigned int memType;
	int memIndex[4];

	if (digDriver->playing_21)
	{
		for (int i = 0; i < digDriver->n_samples_24; i++)
		{
			digDriver->samples_23[i].sam_var[548] = digDriver->samples_23[i].status_1;
			if (digDriver->samples_23[i].status_1 == 4)
				digDriver->samples_23[i].status_1 = 8;
		}
		StopDigitalPlayback_A20D0(digDriver);
	}
	memType = 2 * preference_181DAC[7] | preference_181DAC[8];
	if (memType <= 3)
	{
		switch (memType)
		{
		case 0u:
			memIndex[0] = 0;
			memIndex[1] = 1;
			memIndex[2] = 2;
			memIndex[3] = 3;
			break;
		case 1u:
			memIndex[0] = 1;
			memIndex[1] = 0;
			memIndex[2] = 3;
			memIndex[3] = 2;
			break;
		case 2u:
			memIndex[0] = 2;
			memIndex[1] = 3;
			memIndex[2] = 0;
			memIndex[3] = 1;
			break;
		case 3u:
			memIndex[0] = 3;
			memIndex[1] = 2;
			memIndex[2] = 1;
			memIndex[3] = 0;
			break;
		}
	}
	for (int i = 0; i < 4; i++)
	{
		if (digDriver->DDT_1->format_supported[memIndex[i]])
		{
			digDriver->hw_format_6 = memIndex[i];
			break;
		}
	}
	digDriver->hw_mode_flags_7 = 1;
	digDriver->DMA_rate_5 = 1;
	switch (digDriver->hw_format_6)
	{
	case 0u:
		digDriver->channels_per_sample_15 = 1;
		digDriver->bytes_per_channel_16 = 1;
		break;
	case 1u:
		digDriver->channels_per_sample_15 = 1;
		digDriver->bytes_per_channel_16 = 2;
		break;
	case 2u:
		digDriver->channels_per_sample_15 = 2;
		digDriver->bytes_per_channel_16 = 1;
		break;
	case 3u:
		digDriver->channels_per_sample_15 = 2;
		digDriver->bytes_per_channel_16 = 2;
		break;
	}
	digDriver->half_buffer_size_4 = 2048;
	digDriver->DST_2->DMA_buffer_A = nullptr;
	digDriver->DST_2->DMA_buffer_B = nullptr;
	if (digDriver->playing_21)
	{
		for (int i = 0; i < digDriver->n_samples_24; i++)
			digDriver->samples_23[i].status_1 = digDriver->samples_23[i].sam_var[548];
		StartDigitalPlayback_A2070(digDriver);
	}
	return true;
}

int16_t envstring[24] = {
	220,7,01,05,-1,-1,-1,-1,
	-1,-1,-1,-1,220,05,01,05,
	-1,-1,-1,-1,-1,-1,-1,-1
};

//----- (000A2C80) --------------------------------------------------------
int InitEnvs_A2C80(HDIGDRIVER hDigDriver, IO_PARMS*  /*a2*/)//283c80
{
	int16_t envs[24];
	VDI_CALL vdiCall;
	qmemcpy((void*)&(hDigDriver->drvr_0->VHDR_4->IO), envs, 24);
	return AilCallDriver_91F70(hDigDriver->drvr_0, 772, &vdiCall, nullptr);
}

//----- (000A2EA0) --------------------------------------------------------
HDIGDRIVER CreateDigDriver_A2EA0(AIL_DRIVER* ailDriver, IO_PARMS IO)//283ea0
{
	VDI_CALL outCall;
	HDIGDRIVER result;
	uint32_t dmaSeg;
	uint32_t dmaSel;
	uint8_t* dmaBuffer;
	
	bool ioInitited = false;
	HDIGDRIVER digDriver = (_DIG_DRIVER*)malloc(sizeof(_DIG_DRIVER));

	digDriver->hw_format_6 = 0;
	digDriver->hw_mode_flags_7 = 0;

	if (digDriver)
	{
		digDriver->drvr_0 = ailDriver;
		if (digDriver->drvr_0->type_5)
		{
			qmemcpy(textBuffer_181C90, (void*)".DIG driver required\n", 22);
			FreeMem_9D490(digDriver, 140);
			result = 0;
		}
		else
		{
			AilCallDriver_91F70(digDriver->drvr_0, 769, nullptr, &outCall);//354fa8
			digDriver->DDT_1 = (DIG_DDT*)sound_buffer[0];
			digDriver->DST_2 = (DIG_DST*)sound_buffer[1];
			digDriver->buffer_flag_13 = digDriver->DST_2->active_buffer;
			digDriver->last_buffer_14 = -1;
			digDriver->playing_21 = 0;
			digDriver->quiet_22 = 0;
			digDriver->n_active_samples_25 = 0;
			digDriver->master_volume_26 = 127;
			memset(&ioParms_181D90, -1, 24);
			ioInitited = false;
			if (&IO)
			{
				qmemcpy(&ioParms_181D90, (void*)&IO, 24);
				if (InitEnvs_A2C80(digDriver, &IO))
				{
					ioInitited = true;
				}
			}
			if (ioInitited)
			{
				ioParms_181D90 = IO;
				digDriver->DMA_buf_10 = nullptr;

				{
					if (!AllocMem_9D4D0(1,&dmaBuffer, &dmaSel, &dmaSeg))
					{
						qmemcpy(textBuffer_181C90, (void*)"Could not allocate DMA buffers\n", 32);
						FreeMem_9D490(digDriver, 140);
						return 0;
					}
					if (digDriver->DMA_buf_10)
					{
						FreeMem_9D560((uint8_t*)digDriver->DMA_buf_10);
					}
					digDriver->DMA_buf_10 = dmaBuffer;
					digDriver->DMA_sel_9 = dmaSel;
					digDriver->DMA_seg_8 = dmaSeg;
				}
				if (SetDigitalHardwareFormat_A2650(digDriver))
				{
					AilCallDriver_91F70(digDriver->drvr_0, 773, nullptr, nullptr);
					digDriver->drvr_0->initialized_6 = 1;
					digDriver->samples_per_buffer_18 = digDriver->half_buffer_size_4 / (digDriver->bytes_per_channel_16 * digDriver->channels_per_sample_15);
					digDriver->channels_per_buffer_17 = digDriver->half_buffer_size_4 / digDriver->bytes_per_channel_16;
					digDriver->build_size_19 = 4 * digDriver->channels_per_buffer_17;
					digDriver->build_buffer_20 = (int32_t*)malloc(digDriver->build_size_19);
					if (digDriver->build_buffer_20)
					{
						digDriver->n_samples_24 = preference_181DAC[4];
						digDriver->samples_23 = (_SAMPLE*)malloc(sizeof(_SAMPLE) * digDriver->n_samples_24);
						if (digDriver->samples_23)
						{
							for (int i = 0; i < digDriver->n_samples_24; i++)
							{
								digDriver->samples_23[i].status_1 = AilSampleLoaded;
								digDriver->samples_23[i].driver_0 = digDriver;
								digDriver->samples_23[i].channel = -1;
							}
							//digDriver->timer_3 = AilRegisterTimer_92600(sub_A2450);
							digDriver->timer_3 = 1;
							if (digDriver->timer_3 == -1)
							{
								qmemcpy(textBuffer_181C90, (void*)"Out of timer handles\n", 22);
								if (ailDriver->PM_ISR_7 != -1)
									AilRestoreUSE16ISR_91E90(ailDriver->PM_ISR_7);
								AilCallDriver_91F70(digDriver->drvr_0, 774, nullptr, nullptr);
								digDriver->n_samples_24 = 0;
								FreeMem_9D560((uint8_t*)digDriver->DMA_buf_10);
								FreeMem_9D490(digDriver->samples_23, sizeof(_SAMPLE) * digDriver->n_samples_24);
								FreeMem_9D490(digDriver->build_buffer_20, digDriver->build_size_19);
								FreeMem_9D490(digDriver, 140);
								result = 0;
							}
							else
							{
								result = digDriver;
							}
						}
						else
						{
							qmemcpy(textBuffer_181C90, (void*)"Could not allocate SAMPLE structures\n", 38);
							if (ailDriver->PM_ISR_7 != -1)
								AilRestoreUSE16ISR_91E90(ailDriver->PM_ISR_7);
							AilCallDriver_91F70(digDriver->drvr_0, 774, nullptr, nullptr);
							digDriver->n_samples_24 = 0;
							FreeMem_9D560((uint8_t*)digDriver->DMA_buf_10);
							FreeMem_9D490(digDriver->samples_23, digDriver->build_size_19);
							FreeMem_9D490(digDriver, 140);
							result = 0;
						}
					}
					else
					{
						qmemcpy(textBuffer_181C90, (void*)"Could not allocate build buffer\n", 33);
						if (ailDriver->PM_ISR_7 != -1)
							AilRestoreUSE16ISR_91E90(ailDriver->PM_ISR_7);
						AilCallDriver_91F70(digDriver->drvr_0, 774, nullptr, nullptr);
						digDriver->n_samples_24 = 0;
						FreeMem_9D560((uint8_t*)digDriver->DMA_buf_10);
						FreeMem_9D490(digDriver, 140);
						result = 0;
					}
				}
				else
				{
					FreeMem_9D560((uint8_t*)digDriver->DMA_buf_10);
					FreeMem_9D490(digDriver, 140);
					result = 0;
				}
			}
			else
			{
				qmemcpy(textBuffer_181C90, (void*)"Digital sound hardware not found\n", 34);
				FreeMem_9D490(digDriver, 140);
				result = 0;
			}
		}
	}
	else
	{
		qmemcpy(textBuffer_181C90, (void*)"Could not allocate memory for driver\n", 38);
		result = 0;
	}
	return result;
}

//----- (000A3600) --------------------------------------------------------
HDIGDRIVER AilApiInstallDigDriverFile_A3600(char* filename, IO_PARMS* IO)//284600
{
	long fileLenght;
	HDIGDRIVER result;
	uint8_t* fileBuffer;
	HDIGDRIVER hdigDriver;
	AIL_DRIVER* ailDriver;

	fileBuffer = ReadFile_9DEA0(filename, nullptr);
	if (fileBuffer)
	{
		fileLenght = GetFileLenght_9DE20(filename);
		ailDriver = AilInstallDriver_93010(fileBuffer, fileLenght);
		x_free((void*)fileBuffer);
		if (ailDriver)
		{
			//   IO
			hdigDriver = CreateDigDriver_A2EA0(ailDriver, *IO);
			if (!hdigDriver)
				AilUninstallDriver_93160(ailDriver);
			result = hdigDriver;
		}
		else
		{
			result = 0;
		}
	}
	else
	{
		strcpy(textBuffer_181C90, "Driver file not found\n");
		result = 0;
	}
	return result;
}

//----- (000A3720) --------------------------------------------------------
int AilApiInstallDigINI_A3720(HDIGDRIVER* dig, char* digPath)//284720
{
	int result;
	AIL_INI ailIni;
	if (AilReadIniFile_92190(&ailIni, digPath))
	{//3550c8 - SB16.DIG  //355148 - 220
		*dig = AilInstallDigDriverFile_93330(ailIni.driver_path, &ailIni.IO);
		if (*dig)
			result = 0;
		else
			result = 2;
	}
	else
	{
		qmemcpy(textBuffer_181C90, (void*)"Unable to open file DIG.INI\n", 29);
		result = 1;
	}
	return result;
}

//----- (000A37A0) --------------------------------------------------------
int UninstallDigitalDriver_A37A0(HDIGDRIVER a1)
{
	return AilUninstallDriver_93160(a1->drvr_0);
}

//----- (000A3820) --------------------------------------------------------
HSAMPLE AllocateSampleHandle_A3820(HDIGDRIVER dig)//284820
{
	HSAMPLE hSample1;
	HSAMPLE result;
	int i;

	AilLock_91BD0();

	//Find next sample not loaded
	for (i = 0; i < dig->n_samples_24 && dig->samples_23[i].status_1 != AilSampleLoaded; i++)
		;
	if (i == dig->n_samples_24)
	{
		qmemcpy(textBuffer_181C90, (void*)"Out of sample handles\n", 23);
		AilUnlock_91BF0();
		result = 0;
	}
	else
	{
		hSample1 = &dig->samples_23[i];
		AilInitSample_93830(hSample1);
		AilUnlock_91BF0();
		result = hSample1;
	}
	return result;
}

//----- (000A38E0) --------------------------------------------------------
void InitSample_A38E0(HSAMPLE S)//2848e0
{
	if (S)
	{
		S->status_1 = AilSampleStopped;
		S->start_2_3[0] = 0;
		S->start_2_3[1] = 0;
		S->len_4_5[0] = 0;
		S->len_4_5[1] = 0;
		S->target_volume_6 = 0;
		S->pos_7 = 0;
		S->done_8 = 0;
		S->id_9 = 0;
		S->current_buffer_10 = 0;
		S->last_buffer_11 = -2;
		S->loop_count_12 = 1;
		S->format_13 = 0;
		S->flags_14 = 0;
		S->playback_rate_15 = 11025;
		S->volume_16 = preference_181DAC[5];
		if (S->vol_scale_18[0][6] && S->vol_scale_18[0][6] != 1)
			S->pan_17 = 64;
		else
			S->pan_17 = 0;
		S->sam_var[530] = 0;
		S->sam_var[531] = 0;
		S->sam_var532_EOS_ptr = 0;
		InitSampleVolume_A2110(S);
	}
}

void InitHqsound(HSAMPLE S) {
	//test mark
	bool same_mark = S->start_44mhz != nullptr && S->len44mark == S->len_4_5[0];
	int comparesize = sample_mark;
	if (comparesize > S->len_4_5[0])comparesize = S->len_4_5[0];
	for (int i = 0; i < comparesize; i++)
	{
		if (S->mark44mark[i] != ((uint8_t*)S->start_2_3[0])[i])
		{
			same_mark = false;
			break;
		}
	}
	//test mark

	if (!same_mark)
	{
		for (int i = 0; i < comparesize; i++)
		{
			S->mark44mark[i] = ((uint8_t*)S->start_2_3[0])[i];
		}

		if (S->start_44mhz != nullptr)
		{
			SOUND_end_sample(S); // port: the mixer thread still reads the old buffer
			free(S->start_44mhz);
		}
		S->len44mark = S->len_4_5[0];
		if (fixspeedsound)
			S->start_44mhz = malloc(S->len_4_5[0] * 2 * 2 * 2 * 2);
		else
			S->start_44mhz = malloc(S->len_4_5[0] * 2 * 2 * 2);

		uint16_t lastval = ((uint8_t*)S->start_2_3[0])[0] * 256;
		uint16_t actval;
		int16_t val1, val3;
		for (int i = 0; i < S->len_4_5[0]; i++)
		{
			actval = ((uint8_t*)S->start_2_3[0])[i] * 256;
			val1 = lastval - 0x8000;
			val3 = (lastval * 0.5 + actval * 0.5) - 0x8000;
			if (fixspeedsound) {
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[0 + i * 16]) = val1;
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[2 + i * 16]) = val1;
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[4 + i * 16]) = val1;
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[6 + i * 16]) = val1;
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[8 + i * 16]) = val3;
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[10 + i * 16]) = val3;
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[12 + i * 16]) = val3;
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[14 + i * 16]) = val3;
			}
			else {
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[0 + i * 8]) = val1;
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[2 + i * 8]) = val1;
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[4 + i * 8]) = val3;
				(*(int16_t*)&((uint8_t*)S->start_44mhz)[6 + i * 8]) = val3;
			}
			if (i < S->len_4_5[0] + 1)lastval = actval;
		}
		lastval = actval;
	}
};

//----- (000A3A30) --------------------------------------------------------
void SetSampleAddress_A3A30(HSAMPLE S, uint8_t* start, uint32_t len)
{
	if (S)
	{
		S->start_2_3[0] = start;
		S->start_2_3[1] = 0;
		S->len_4_5[0] = len;
		S->len_4_5[1] = 0;
		if (hqsound)
			InitHqsound(S);
	}
}

//----- (000A3A70) --------------------------------------------------------
void SetSampleType_A3A70(HSAMPLE S, int32_t channels, uint32_t byteSampleType)//284a70
{
	if (S)
	{
		if (channels != S->format_13 || (byteSampleType != S->flags_14))
		{
			S->format_13 = channels;
			S->flags_14 = byteSampleType;
			InitSampleVolume_A2110(S);
		}
	}
}

//----- (000A3AC0) --------------------------------------------------------
int32_t GetSamplePlaybackRate_A3AC0(HSAMPLE S)//284ac0
{
	int32_t result;
	if (S)
		result = S->playback_rate_15;
	else
		result = 0;
	return result;
}

//----- (000A3AF0) --------------------------------------------------------
void SetSamplePlaybackRate_A3AF0(HSAMPLE S, int32_t playback_rate)//284af0
{
	if (S)
	{
		S->playback_rate_15 = playback_rate;
	}
}

//----- (000A3B10) --------------------------------------------------------
int32_t GetSampleVolume_A3B10(HSAMPLE S)//284b10
{
	int32_t result;

	if (S)
		result = S->volume_16;
	else
		result = 0;
	return result;
}

//----- (000A3B40) --------------------------------------------------------
void SetSampleVolume_A3B40(HSAMPLE S, int32_t volume) //284b40
{
	if (S)
	{
		if (volume != S->volume_16)
		{
			S->volume_16 = volume;
			InitSampleVolume_A2110(S);
		}
	}
}

//----- (000A3B80) --------------------------------------------------------
int32_t GetSampleVolumePan_A3B80(HSAMPLE S)//284b80
{
	int32_t result;

	if (S)
		result = S->pan_17;
	else
		result = 0;
	return result;
}

//----- (000A3BB0) --------------------------------------------------------
void SetSampleVolumePan_A3BB0(HSAMPLE S, int32_t volume)//284bb0
{
	if (S)
	{
		if (volume != S->pan_17)
		{
			S->pan_17 = volume;
			SOUND_set_sample_volume_panning(S, volume);
		}
	}
}

//----- (000A3C90) --------------------------------------------------------
void SetSampleLoopCount_A3C90(HSAMPLE S, int loop_count)//284c90
{
	if (S)
	{
		S->loop_count_12 = loop_count;
	}
}

void ApiAilStartSample_A3CB0(HSAMPLE S)//284cb0
{
	if (S)
	{
		if (S->status_1 != 1)
		{
			S->status_1 = AilSampleStarted;
			SOUND_start_sample(S);
		}
	}
}

void ApiAilEndSample_A3DA0(HSAMPLE S)//284da0
{
	if (S)
	{
		if (S->status_1 != 1)
		{
			if (S->status_1 != AilSampleStopped)
			{
				S->status_1 = AilSampleStopped;
				SOUND_end_sample(S);
				//original AIL_end_sample (0xA3DA0) calls the end-of-sample callback (sample+0x850)
				if (S->sam_var532_EOS_ptr)
					S->sam_var532_EOS_ptr();
			}
		}
	}
}

//----- (000A3EB0) --------------------------------------------------------
EOS_callback_type RegisterEosCallback_A3EB0(HSAMPLE S, EOS_callback_type EOS)//284eb0
{
	EOS_callback_type result; // ST04_4
	if (!S)
		return 0;
	result = S->sam_var532_EOS_ptr;
	S->sam_var532_EOS_ptr = EOS;
	return result;
}

//----- (000A3F00) --------------------------------------------------------
void SetSampleUserData_A3F00(HSAMPLE S, int index, int  /*a3*/)//284f00
{
	//int result; // eax

	if (S)
	{
		//result = a3;
		//*(x_DWORD *)(4 * a2 + S + 2132) = a3;
		//S->sam_var[533 + index];
	}
	//return result;
}

//----- (000A3F30) --------------------------------------------------------
int SampleUserData_A3F30(HSAMPLE S, int index)//284f30
{
	int v3; // [esp+0h] [ebp-4h]

	if (S)
		v3 = S->sam_var[533 + index];
	else
		v3 = 0;
	return v3;
}

//----- (000A3F70) --------------------------------------------------------
void SetDigitalMasterVolume_A3F70(HDIGDRIVER driver, int a2)//284f70
{
	driver->master_volume_26 = a2;
	for (int i = 0;i< driver->n_samples_24; i++)
	{		
		if (driver->samples_23[i].len_4_5[0] != 1)
			InitSampleVolume_A2110(&driver->samples_23[i]);
	}
}

//----- (000A43E0) --------------------------------------------------------
void ProcessSampleBlock_A43E0(HSAMPLE sample)//2853e0
{
}

//----- (000A47C0) --------------------------------------------------------
void SubSetSampleFile_A47C0(uint8_t* pWaveData, HSAMPLE S)//2857c0
{
	int index = 12;

	for (int i = _strnicmp((const char*)&pWaveData[12], "fmt ", 4); i; i = _strnicmp((const char*)&pWaveData[index], "fmt ", 4))
		index += (*(int32_t*)&pWaveData[index +4] & 1) + *(int32_t*)&pWaveData[index + 4] + 8;

	int16_t numChannels = *(int16_t*)&pWaveData[index + 10];
	int16_t bytesPerSample = *(int16_t*)&pWaveData[index + 22];
	int32_t sampleRate = *(int32_t*)&pWaveData[index + 12];

	if (numChannels == 1 && bytesPerSample == 8)
	{
		AilSetSampleType_93AB0(S, 0, 0);
	}
	else if (numChannels == 2 && bytesPerSample == 8)
	{
		AilSetSampleType_93AB0(S, 2, 0);
	}
	else if (numChannels == 1 && bytesPerSample == 16)
	{
		AilSetSampleType_93AB0(S, 1, 1);
	}
	else if (numChannels == 2 && bytesPerSample == 16)
	{
		AilSetSampleType_93AB0(S, 3, 1);
	}
	AilSetSamplePlaybackRate_93D90(S, sampleRate);

	index = 12;
	for (int j = _strnicmp((const char*)&pWaveData[12], "data", 4); j; j = _strnicmp((const char*)&pWaveData[index], "data", 4))
		index += (*(int32_t*)&pWaveData[index + 4] & 1) + *(int32_t*)&pWaveData[index + 4] + 8;

	AilSetSampleAddress_93A10(S, &pWaveData[index + 8], *(int32_t*)&pWaveData[index + 4]);
}

//----- (000A4B20) --------------------------------------------------------
bool SetSampleFile_A4B20(HSAMPLE S, uint8_t* pWavData, int32_t block)//285b20
{
	if (pWavData != NULL)
	{
		bool soundStringOk;
		if (!_strnicmp((const char*)&pWavData[0], "Creative", 8))
		{
			soundStringOk = false;
		}
		else
		{
			if (_strnicmp((const char*)&pWavData[8], "WAVE", 4))
			{
				qmemcpy(textBuffer_181C90, (void*)"Unrecognized digital audio file type\n", 38);
				return false;
			}
			soundStringOk = true;
		}
		if (soundStringOk)
		{
			if (soundStringOk)
			{
				S->sam_var[547] = 0;
				SubSetSampleFile_A47C0(pWavData, S);
			}
		}
		else
		{
			S->sam_var542 = &pWavData[*(uint16_t*)&pWavData[20]];
			S->sam_var[545] = block;
			S->sam_var[546] = block == -1;
			S->sam_var[547] = 0;
			ProcessSampleBlock_A43E0(S);
		}
		if (S->sam_var[547] != -1)
			return true;
		strcpy(textBuffer_181C90, "Invalid or missing data block\n");
	}
	return false;
}

//----- (000A4E10) --------------------------------------------------------
signed int GetMidiMessageLength_A4E10(char input)//285e10
{
	switch (input & 0xF0)
	{
		case 0x80:
		case 0x90:
		case 0xA0:
		case 0xB0:
		case 0xE0:
			return 3;
		case 0xC0:
		case 0xD0:
			return 2;
	}
	return 0;
}

//----- (000A4EB0) --------------------------------------------------------
void FlushMidiBuffer_A4EB0(HMDIDRIVER hMdiDriver)//285eb0
{
	VDI_CALL vdiCall;
	if (hMdiDriver->message_count > 0)
	{
		AilCallDriver_91F70(hMdiDriver->drvr_0, 1282, &vdiCall, nullptr);
		hMdiDriver->message_count = 0;
		hMdiDriver->offset = 0;
	}
}

//----- (000A4F10) --------------------------------------------------------
void SendMidiChannelMessage_A4F10(HMDIDRIVER hMdiDriver, char par1, char par2, char par3)//285f10
{
	int length = GetMidiMessageLength_A4E10(par1);
	if (length + hMdiDriver->offset > 0x200)
		FlushMidiBuffer_A4EB0(hMdiDriver);
	hMdiDriver->DST_2->MIDI_data[hMdiDriver->offset++] = par1;
	hMdiDriver->DST_2->MIDI_data[hMdiDriver->offset++] = par2;
	if (length == 3)
		hMdiDriver->DST_2->MIDI_data[hMdiDriver->offset++] = par3;
	hMdiDriver->message_count++;
}

//----- (000A4FD0) --------------------------------------------------------
void SendMidiSysExMessage_A4FD0(HMDIDRIVER hMdiDriver, uint8_t* message, unsigned int length)//285fd0
{
	FlushMidiBuffer_A4EB0(hMdiDriver);
	memmove(hMdiDriver->DST_2->MIDI_data, message, length <= 0x200 ? length : 0x200);
	hMdiDriver->message_count++;
	FlushMidiBuffer_A4EB0(hMdiDriver);
}

//----- (000A5040) --------------------------------------------------------
int32_t ReadMidiVariableLength_A5040(uint8_t** ptr)//286040
{
	int32_t value = 0;
	for (int i = 4; i > 0; i--)
	{
		uint8_t byte = *(*ptr)++;
		value = (value << 7) | (byte & 0x7F);
		if (!(byte & 0x80))
			break;
	}
	return value;
}

//----- (000A50A0) --------------------------------------------------------
unsigned int SwapEndian32_A50A0(int a1)
{
	return ((a1 & 0xFF000000) >> 24)
		+ ((a1 & 0xFF0000u) >> 8)
		+ ((unsigned __int16)(a1 & 0xFF00) << 8)
		+ ((unsigned __int8)a1 << 24);
}

//----- (000A50F0) --------------------------------------------------------
uint8_t* FindXmidiSequence_A50F0(uint8_t* a1, int a2)
{
	uint8_t* v3; // [esp+0h] [ebp-Ch]
	uint8_t* v4; // [esp+4h] [ebp-8h]
	unsigned int v5; // [esp+8h] [ebp-4h]
	uint8_t* i; // [esp+1Ch] [ebp+10h]

	v5 = 0;
	do
	{
		a1 += v5;
		if (strncmp((const char*)a1, "FORM", 4) && strncmp((const char*)a1, "CAT ", 4))
			return 0;
		v5 = SwapEndian32_A50A0(*(x_DWORD*)(a1 + 4)) + 8;
	} while (strncmp((const char*)(a1 + 8), "XMID", 4));
	if (!strncmp((const char*)a1, "FORM", 4))
	{
		if (a2)
			v3 = 0;
		else
			v3 = a1;
	}
	else
	{
		v4 = v5 + a1;
		for (i = a1 + 12; i < v4; i += SwapEndian32_A50A0(*(x_DWORD*)(i + 4)) + 8)
		{
			if (!strncmp((const char*)(i + 8), "XMID", 4) && --a2 == -1)
				return i;
		}
		v3 = 0;
	}
	return v3;
}
// 99682: using guessed type x_DWORD strncmp(x_DWORD, x_DWORD, x_DWORD);

//controller logged in CTRL_LOG, nullptr = not logged
static int32_t* CtrlLogController(CTRL_LOG* log, unsigned int controller, int channel)
{
	switch (controller)
	{
		case 1: return &log->mod[channel];
		case 6: return &log->bend_range[channel];
		case 7: return &log->vol[channel];
		case 10: return &log->pan[channel];
		case 11: return &log->exp[channel];
		case 64: return &log->sus[channel];
		case 91: return &log->reverb[channel];
		case 93: return &log->chorus[channel];
		case 107: return &log->c_mute[channel];
		case 110: return &log->c_lock[channel];
		case 111: return &log->c_prot[channel];
		case 112: return &log->c_v_prot[channel];
		case 114: return &log->bank[channel];
		case 115: return &log->indirect[channel];
		case 119: return &log->callback[channel];
	}
	return nullptr;
}

//----- (000A5210) --------------------------------------------------------
int GetLoggedMidiControlValue_A5210(CTRL_LOG* log, char status, unsigned int data_1)//286210
{
	int channel = status & 0xF;
	switch (status & 0xF0)
	{
		case 0xB0:
		{
			int32_t* value = CtrlLogController(log, data_1, channel);
			return value ? *value : -1;
		}
		case 0xC0:
			return log->program[channel];
		case 0xE0:
			return (log->pitch_h[channel] << 7) | log->pitch_l[channel];
	}
	return -1;
}

//----- (000A5530) --------------------------------------------------------
void LogMidiControlValue_A5530(CTRL_LOG* log, char status, unsigned int data_1, unsigned __int8 data_2)//286530
{
	int channel = status & 0xF;
	switch (status & 0xF0)
	{
		case 0xB0:
		{
			int32_t* value = CtrlLogController(log, data_1, channel);
			if (value)
				*value = data_2;
			break;
		}
		case 0xC0:
			log->program[channel] = (uint8_t)data_1;
			break;
		case 0xE0:
			log->pitch_l[channel] = (uint8_t)data_1;
			log->pitch_h[channel] = data_2;
			break;
	}
}

//----- (000A5850) --------------------------------------------------------
void SendSequenceMidiMessage_A5850(HSEQUENCE hSequence, char status, unsigned int data_1, signed int data_2, int fromSequence)//286850
{
	HMDIDRIVER mdi = hSequence->driver_0;
	int type = status & 0xF0;
	int channel = status & 0xF;
	int phys = hSequence->chan_map_37[channel];
	if (type == 0xB0 || type == 0xC0 || type == 0xE0)
		LogMidiControlValue_A5530(&hSequence->shadow_53, status, data_1, data_2);
	if (type == 0xB0)
	{
		if (fromSequence && hSequence->shadow_53.indirect[channel] != -1)
		{
			data_2 = hSequence->shadow_53.indirect[channel];
			hSequence->shadow_53.indirect[channel] = -1;
		}
		switch (data_1)
		{
			case 6:
				SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 100, 0, 0);
				SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 101, 0, 0);
				SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 38, 0, 0);
				break;
			case 7:
				data_2 = hSequence->volume_14 * data_2 * mdi->master_volume / 16129;
				if (data_2 > 127)
					data_2 = 127;
				if (data_2 < 0)
					data_2 = 0;
				break;
			case 108:
				if (hSequence->prefix_callback_7)
					hSequence->shadow_53.indirect[channel] = ((int(*)(HSEQUENCE, int, int))hSequence->prefix_callback_7)(hSequence, channel, data_2);
				break;
			case 109:
				AilBranchIndex_97480(hSequence, data_2);
				return;
			case 110:
				if (data_2 >= 64)
				{
					if (mdi->lock[phys] != 1)
					{
						int locked = AilLockChannel_97F90(mdi);
						if (locked)
						{
							AilMapSequenceChannel_98170(hSequence, channel + 1, locked);
							mdi->locker[locked - 1] = hSequence;
						}
					}
				}
				else if (mdi->lock[phys] == 1)
				{
					StopSequenceChannelNotes_A5F30(hSequence, channel);
					AilReleaseChannel_980D0(mdi, phys + 1);
					AilMapSequenceChannel_98170(hSequence, channel + 1, channel + 1);
				}
				return;
			case 111:
				if (mdi->lock[phys] != 1)
					mdi->lock[phys] = data_2 >= 64 ? 2 : 0;
				return;
			case 115:
				if (hSequence->ICA_6)
					hSequence->shadow_53.indirect[channel] = hSequence->ICA_6[data_2];
				break;
			case 116:
				for (int i = 0; i < FOR_NEST; i++)
				{
					if (hSequence->FOR_loop_count_33[i] == -1)
					{
						hSequence->FOR_loop_count_33[i] = data_2;
						hSequence->FOR_ptrs[i] = hSequence->EVNT_ptr_5;
						break;
					}
				}
				return;
			case 117:
				if (data_2 >= 64)
				{
					int j;
					for (j = FOR_NEST - 1; j >= 0; j--)
						if (hSequence->FOR_loop_count_33[j] != -1)
							break;
					if (j != -1)
					{
						if (hSequence->FOR_loop_count_33[j] == 0)
							hSequence->EVNT_ptr_5 = hSequence->FOR_ptrs[j];
						else if (--hSequence->FOR_loop_count_33[j] != 0)
							hSequence->EVNT_ptr_5 = hSequence->FOR_ptrs[j];
						else
							hSequence->FOR_loop_count_33[j] = -1;
					}
				}
				return;
			case 118:
				hSequence->beat_count_23 = 0;
				hSequence->measure_count_24 = 0;
				hSequence->beat_fraction_27 = -hSequence->time_fraction_26;
				if (hSequence->beat_callback_9)
					((void(*)(HMDIDRIVER, HSEQUENCE, int, int))hSequence->beat_callback_9)(mdi, hSequence, 0, 0);
				return;
			case 119:
				if (hSequence->trigger_callback_8_32)
					((int(*)(HSEQUENCE, int, int))hSequence->trigger_callback_8_32)(hSequence, channel, data_2);
				return;
		}
	}
	if (mdi->lock[phys] == 1 && mdi->locker[phys] != hSequence)
		return;
	if (type == 0x90)
		mdi->notes[phys]++;
	else if (type == 0x80)
		mdi->notes[phys]--;
	mdi->user[phys] = hSequence;
	if (type == 0x90 && hSequence->shadow_53.c_mute[channel] >= 64)
		return;
	if (mdi->event_trap && ((int(*)(HMDIDRIVER, HSEQUENCE, int, int, int))mdi->event_trap)(mdi, hSequence, phys | type, data_1, data_2))
		return;
	SendMidiChannelMessage_A4F10(mdi, phys | type, data_1, data_2);
}

//----- (000A5E50) --------------------------------------------------------
void StopAllSequenceNotes_A5E50(HSEQUENCE hSequence)//286e50
{
	int count = 0;
	for (int i = 0; i < MAX_NOTES; i++)
	{
		if (hSequence->note_chan[i] != -1)
		{
			SendSequenceMidiMessage_A5850(hSequence, hSequence->note_chan[i] | 0x80, hSequence->note_num[i], 0, 0);
			hSequence->note_chan[i] = -1;
			count++;
		}
	}
	hSequence->note_count = 0;
	FlushMidiBuffer_A4EB0(hSequence->driver_0);
	if (count && !AilBackground_92160())
		AilDelay_920D0(3);
}

//----- (000A5F30) --------------------------------------------------------
void StopSequenceChannelNotes_A5F30(HSEQUENCE hSequence, int channel)//286f30
{
	for (int i = 0; i < MAX_NOTES; i++)
	{
		if (hSequence->note_chan[i] == channel)
		{
			SendSequenceMidiMessage_A5850(hSequence, hSequence->note_chan[i] | 0x80, hSequence->note_num[i], 0, 0);
			hSequence->note_chan[i] = -1;
		}
	}
	FlushMidiBuffer_A4EB0(hSequence->driver_0);
}

//----- (000A5FD0) --------------------------------------------------------
void RestoreSequenceChannelState_A5FD0(HSEQUENCE hSequence, int channel)//286fd0
{
	CTRL_LOG* log = &hSequence->shadow_53;
	if (log->bank[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 114, log->bank[channel], 0);
	if (log->program[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xC0, log->program[channel], 0, 0);
	if (log->pitch_h[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xE0, log->pitch_l[channel], log->pitch_h[channel], 0);
	if (log->c_mute[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 107, log->c_mute[channel], 0);
	if (log->c_prot[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 111, log->c_prot[channel], 0);
	if (log->c_v_prot[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 112, log->c_v_prot[channel], 0);
	if (log->mod[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 1, log->mod[channel], 0);
	if (log->vol[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 7, log->vol[channel], 0);
	if (log->pan[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 10, log->pan[channel], 0);
	if (log->exp[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 11, log->exp[channel], 0);
	if (log->sus[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 64, log->sus[channel], 0);
	if (log->reverb[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 91, log->reverb[channel], 0);
	if (log->chorus[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 93, log->chorus[channel], 0);
	if (log->bend_range[channel] != -1)
		SendSequenceMidiMessage_A5850(hSequence, channel | 0xB0, 6, log->bend_range[channel], 0);
}

//----- (000A6370) --------------------------------------------------------
void ResetSequenceState_A6370(HSEQUENCE hSequence)//287370
{
	for (int i = 0; i < NUM_CHANS; i++)
		hSequence->chan_map_37[i] = i;
	memset((void*)&hSequence->shadow_53, -1, sizeof(CTRL_LOG));
	for (int i = 0; i < FOR_NEST; i++)
		hSequence->FOR_loop_count_33[i] = -1;
	for (int i = 0; i < MAX_NOTES; i++)
		hSequence->note_chan[i] = -1;
	hSequence->note_count = 0;
	hSequence->interval_count_12 = 0;
	hSequence->beat_count_23 = 0;
	hSequence->measure_count_24 = -1;
	hSequence->beat_fraction_27 = 0;
	hSequence->time_fraction_26 = 0;
	hSequence->time_numerator_25 = 4;
	hSequence->time_per_beat_28 = 8000000;
	hSequence->interval_num_13 = 0;
}

//----- (000A6490) --------------------------------------------------------
void RewindSequence_A6490(HSEQUENCE hSequence)
{
	ResetSequenceState_A6370(hSequence);
	hSequence->EVNT_ptr_5 = (uint8_t*)hSequence->EVNT_4 + 8;
}

//----- (000A64C0) --------------------------------------------------------
void RestoreSequenceVolumes_A64C0(HSEQUENCE hSequence)
{
	for (int32_t i = 0; i < NUM_CHANS; i++)
	{
		if (hSequence->shadow_53.vol[i] != -1)
			SendSequenceMidiMessage_A5850(hSequence, i | 0xB0, 7u, hSequence->shadow_53.vol[i], 0);
	}
}

//----- (000A6530) --------------------------------------------------------
int serviceBusy_E4B18 = 0;
void AilXmidiService_A6530(HMDIDRIVER mdi)//287530
{
	if (mdi->disable_5 || serviceBusy_E4B18)
		return;
	serviceBusy_E4B18 = 1;
	HSEQUENCE hSequence = mdi->sequences_6;
	for (uint32_t n = mdi->n_sequences_7; n; n--, hSequence++)
	{
		if (hSequence->status_1 != 4)
			continue;
		bool end = false;
		hSequence->interval_num_13++;
		hSequence->tempo_error_22 += hSequence->tempo_percent_18;
		while (hSequence->tempo_error_22 >= 100)
		{
			hSequence->tempo_error_22 -= 100;
			if (hSequence->note_count > 0)
			{
				for (int i = 0; i < MAX_NOTES; i++)
				{
					if (hSequence->note_chan[i] == -1 || --hSequence->note_time[i] > 0)
						continue;
					SendSequenceMidiMessage_A5850(hSequence, hSequence->note_chan[i] | 0x80, hSequence->note_num[i], 0, 0);
					hSequence->note_chan[i] = -1;
					if (--hSequence->note_count == 0)
						break;
				}
			}
			if (--hSequence->interval_count_12 <= 0)
			{
				while (*hSequence->EVNT_ptr_5 >= 0x80 && !end)
				{
					uint8_t* ptr = hSequence->EVNT_ptr_5;
					int status = *ptr;
					if (status == 0xF0 || status == 0xF7)
					{
						uint8_t* data = ptr + 1;
						int32_t length = ReadMidiVariableLength_A5040(&data);
						length += (int32_t)(data - ptr);
						SendMidiSysExMessage_A4FD0(mdi, ptr, length);
						hSequence->EVNT_ptr_5 += length;
					}
					else if (status == 0xFF)
					{
						int metaType = ptr[1];
						hSequence->EVNT_ptr_5 += 2;
						int32_t length = ReadMidiVariableLength_A5040(&hSequence->EVNT_ptr_5);
						uint8_t* data = hSequence->EVNT_ptr_5;
						if (metaType == 0x2F)
						{
							end = true;
							if (hSequence->loop_count_11 == 0 || --hSequence->loop_count_11 != 0)
							{
								hSequence->EVNT_ptr_5 = (uint8_t*)hSequence->EVNT_4 + 8;
								hSequence->beat_count_23 = 0;
								hSequence->measure_count_24 = -1;
								hSequence->beat_fraction_27 = 0;
								if (hSequence->beat_callback_9)
									((void(*)(HMDIDRIVER, HSEQUENCE, int, int))hSequence->beat_callback_9)(mdi, hSequence, 0, 0);
							}
							else
							{
								AilStopSequence_95DE0(hSequence);
								hSequence->status_1 = 2;
								if (hSequence->EOS_10)
									((void(*)(HSEQUENCE))hSequence->EOS_10)(hSequence);
							}
						}
						else if (metaType == 0x51)
						{
							hSequence->time_per_beat_28 = ((data[0] << 16) + (data[1] << 8) + data[2]) << 4;
						}
						else if (metaType == 0x58)
						{
							hSequence->time_numerator_25 = data[0];
							int shift = data[1] - 2;
							int32_t fraction = 16000000 / preference_181DAC[11];
							hSequence->time_fraction_26 = shift < 0 ? fraction >> -shift : fraction << shift;
							hSequence->beat_fraction_27 = -hSequence->time_fraction_26;
							hSequence->beat_count_23 = 0;
							hSequence->measure_count_24++;
							if (hSequence->beat_callback_9)
								((void(*)(HMDIDRIVER, HSEQUENCE, int, int))hSequence->beat_callback_9)(mdi, hSequence, hSequence->beat_count_23, hSequence->measure_count_24);
						}
						hSequence->EVNT_ptr_5 += length;
					}
					else
					{
						int channel = status & 0x0F;
						SendSequenceMidiMessage_A5850(hSequence, ptr[0], ptr[1], ptr[2], 1);
						if ((status & 0xF0) != 0x90)
						{
							hSequence->EVNT_ptr_5 += GetMidiMessageLength_A4E10(*hSequence->EVNT_ptr_5);
						}
						else
						{
							int slot;
							for (slot = 0; slot < MAX_NOTES; slot++)
								if (hSequence->note_chan[slot] == -1)
									break;
							if (slot == MAX_NOTES)
							{
								strcpy(textBuffer_181C90, "Internal note queue overflow\n");
								AilStopSequence_95DE0(hSequence);
								hSequence->status_1 = 2;
								serviceBusy_E4B18 = 0;
								return;
							}
							hSequence->note_count++;
							hSequence->note_chan[slot] = channel;
							hSequence->note_num[slot] = hSequence->EVNT_ptr_5[1];
							hSequence->EVNT_ptr_5 += 3;
							hSequence->note_time[slot] = ReadMidiVariableLength_A5040(&hSequence->EVNT_ptr_5);
						}
					}
				}
				if (!end)
					hSequence->interval_count_12 = *hSequence->EVNT_ptr_5++;
			}
			if (!end)
			{
				hSequence->beat_fraction_27 += hSequence->time_fraction_26;
				if (hSequence->beat_fraction_27 >= hSequence->time_per_beat_28)
				{
					hSequence->beat_fraction_27 -= hSequence->time_per_beat_28;
					if (++hSequence->beat_count_23 >= hSequence->time_numerator_25)
					{
						hSequence->beat_count_23 = 0;
						hSequence->measure_count_24++;
					}
					if (hSequence->beat_callback_9)
					{
						x_DWORD beat, measure;
						AilSequencePosition_97330(hSequence, &beat, &measure);
						((void(*)(HMDIDRIVER, HSEQUENCE, int, int))hSequence->beat_callback_9)(mdi, hSequence, beat, measure);
					}
				}
			}
		}
		if (end)
			continue;
		if (hSequence->volume_14 != hSequence->volume_target_15)
		{
			hSequence->volume_accum_16 += mdi->interval_time_4;
			while (hSequence->volume_accum_16 >= hSequence->volume_period_17)
			{
				hSequence->volume_accum_16 -= hSequence->volume_period_17;
				if (hSequence->volume_target_15 > hSequence->volume_14)
					hSequence->volume_14++;
				else
					hSequence->volume_14--;
				if (hSequence->volume_14 == hSequence->volume_target_15)
					break;
			}
			if (!(hSequence->interval_num_13 & 7))
				RestoreSequenceVolumes_A64C0(hSequence);
		}
		if (hSequence->tempo_percent_18 != hSequence->tempo_target_19)
		{
			hSequence->tempo_accum_20 += mdi->interval_time_4;
			while (hSequence->tempo_accum_20 >= hSequence->tempo_period_21)
			{
				hSequence->tempo_accum_20 -= hSequence->tempo_period_21;
				if (hSequence->tempo_target_19 > hSequence->tempo_percent_18)
					hSequence->tempo_percent_18++;
				else
					hSequence->tempo_percent_18--;
				if (hSequence->tempo_percent_18 == hSequence->tempo_target_19)
					break;
			}
		}
	}
	FlushMidiBuffer_A4EB0(mdi);
	serviceBusy_E4B18 = 0;
}

static void AilXmidiServiceTimer(void* mdi)
{
	ailInBackground_E3FEE++;
	AilXmidiService_A6530((HMDIDRIVER)mdi);
	ailInBackground_E3FEE--;
}

//----- (000A6E00) --------------------------------------------------------
int SetIoParameters_A6E00(HMDIDRIVER hMdiDriver, IO_PARMS* ioParms)//287e00
{
	IO_PARMS locIoParms;
	IO_PARMS preIoParms;

	qmemcpy(&locIoParms, (void*)ioParms, sizeof(IO_PARMS));
	preIoParms.IO = 0x220;
	preIoParms.IRQ = -1;
	preIoParms.DMA_8_bit = -1;
	preIoParms.DMA_16_bit = -1;
	preIoParms.IO_reserved[0] = -1;
	preIoParms.IO_reserved[1] = -1;
	preIoParms.IO_reserved[2] = -1;
	preIoParms.IO_reserved[3] = -1;
	if (locIoParms.IO < 1)
		locIoParms.IO = preIoParms.IO;
	if (locIoParms.IRQ < 1)
		locIoParms.IRQ = preIoParms.IRQ;
	if (locIoParms.DMA_8_bit < 1)
		locIoParms.DMA_8_bit = preIoParms.DMA_8_bit;
	if (locIoParms.DMA_16_bit < 1)
		locIoParms.DMA_16_bit = preIoParms.DMA_16_bit;
	for (int i = 0; i < 4; i++)
	{
		if (locIoParms.IO_reserved[i] < 1)
			locIoParms.IO_reserved[i] = preIoParms.IO_reserved[i];
	}
	qmemcpy((void*)&hMdiDriver->drvr_0->VHDR_4->IO, &locIoParms, sizeof(IO_PARMS));
	return AilCallDriver_91F70(hMdiDriver->drvr_0, 772, nullptr, nullptr);
}

//----- (000A6FB0) --------------------------------------------------------
HMDIDRIVER InitAilDriver_A6FB0(AIL_DRIVER* ailDriver, IO_PARMS* io)//287fb0
{
	IO_PARMS ioParams;
	VDI_CALL vdiOut;
	const char* oplExt = ".OPL\0";
	bool ioIsSet;

	IO_PARMS* ioParams2 = nullptr;
	HMDIDRIVER result = nullptr;

	HMDIDRIVER hMdiDriver = (HMDIDRIVER)malloc(sizeof(_MDI_DRIVER));
	if (hMdiDriver)
	{
		hMdiDriver->drvr_0 = ailDriver;
		if (hMdiDriver->drvr_0->type_5 == 1)
		{
			AilCallDriver_91F70(hMdiDriver->drvr_0, 769, nullptr, &vdiOut);
			hMdiDriver->DST_2 = (MDI_DST*)sound_buffer[0];
			
			if (oplExt && oplExt[0])
			{
				hMdiDriver->DST_2->GTL_filename = aSamplesPath + std::string((const char*)oplExt);
			}			
			memset(&ioParms_181D90, -1, sizeof(IO_PARMS));
			ioIsSet = false;
			if (io)
			{
				qmemcpy(&ioParms_181D90, (void*)io, sizeof(IO_PARMS));
				if (SetIoParameters_A6E00(hMdiDriver, io))
				{
					ioIsSet = true;
					qmemcpy(&ioParams, (void*)io, sizeof(IO_PARMS));
				}
			}
			if (ioIsSet)
			{
				qmemcpy(&ioParms_181D90, &ioParams, sizeof(IO_PARMS));
				AilCallDriver_91F70(hMdiDriver->drvr_0, 773, nullptr, nullptr);
				hMdiDriver->drvr_0->initialized_6 = 1;
				AilCallDriver_91F70(hMdiDriver->drvr_0, 1281, nullptr, &vdiOut);
				if (vdiOut.AX)
				{
					hMdiDriver->n_sequences_7 = preference_181DAC[12];
					hMdiDriver->sequences_6 = (HSEQUENCE)malloc(sizeof(SEQUENCE) * hMdiDriver->n_sequences_7);
					if (hMdiDriver->sequences_6)
					{
						for (int i = 0; i < hMdiDriver->n_sequences_7; i++)
						{
							hMdiDriver->sequences_6[i].status_1 = 1;
							hMdiDriver->sequences_6[i].driver_0 = hMdiDriver;
						}
						hMdiDriver->event_trap = nullptr;
						hMdiDriver->timbre_trap = nullptr;
						hMdiDriver->message_count = 0;
						hMdiDriver->offset = 0;
						hMdiDriver->interval_time_4 = MicrosecondsPerSecond_F4240 / preference_181DAC[11];
						hMdiDriver->disable_5 = 0;
						hMdiDriver->master_volume = 127;
						for (int i = 0; i < 16; i++)
						{
							hMdiDriver->lock[i] = 0;
							hMdiDriver->locker[i] = nullptr;
							hMdiDriver->owner[i] = nullptr;
							hMdiDriver->user[i] = nullptr;
							hMdiDriver->state[i] = 0;
							hMdiDriver->notes[i] = 0;
						}
						hMdiDriver->timer_3 = 1;
						hMdiDriver->drvr_0->destructor_9 = sub_A6F30;
						hMdiDriver->drvr_0->descriptor_10 = hMdiDriver;
						for (int i = 0; i < 16; i++)
						{
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 114, 0);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xC0, 0, 0);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xE0, 0, 64);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 112, 0);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 1, 0);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 7, preference_181DAC[13]);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 10, 64);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 11, 127);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 64, 0);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 91, 40);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 93, 0);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 100, 0);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 101, 0);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 38, 0);
							SendMidiChannelMessage_A4F10(hMdiDriver, i | 0xB0, 6, preference_181DAC[16]);
							FlushMidiBuffer_A4EB0(hMdiDriver);
							if (!(i & 3))
								AilDelay_920D0(3);
						}
						//loc_A755A: AIL_register_timer(loc_A6530), the AWE32 output calls it at preference 11 Hz
						if (awe32Music)
							Awe32Mdi::SetService(AilXmidiServiceTimer, hMdiDriver, preference_181DAC[11]);
						result = hMdiDriver;
					}
					else
					{
						qmemcpy(textBuffer_181C90, (void*)"Could not allocate SEQUENCE structures\n", 40);
						AilCallDriver_91F70(hMdiDriver->drvr_0, 774, nullptr, nullptr);
						hMdiDriver->drvr_0->initialized_6 = 0;
						FreeMem_9D490(hMdiDriver, 468);
						result = nullptr;
					}
				}
				else
				{
					qmemcpy(textBuffer_181C90, (void*)"Could not initialize instrument manager\n", 41);
					AilCallDriver_91F70(hMdiDriver->drvr_0, 774, nullptr, nullptr);
					hMdiDriver->drvr_0->initialized_6 = 0;
					FreeMem_9D490(hMdiDriver, 468);
					result = nullptr;
				}
			}
			else
			{
				qmemcpy(textBuffer_181C90, (void*)"XMIDI sound hardware not found\n", 32);
				FreeMem_9D490(hMdiDriver, 468);
				result = nullptr;
			}
		}
		else
		{
			qmemcpy(textBuffer_181C90, (void*)".MDI driver required\n", 24);
			FreeMem_9D490(hMdiDriver, 468);
			result = nullptr;
		}
	}
	else
	{
		qmemcpy(textBuffer_181C90, (void*)"Could not allocate memory for driver\n", 38);
		result = nullptr;
	}

	return result;
}

//----- (000A77D0) --------------------------------------------------------
HMDIDRIVER AilApiInstallMDIIni_A77D0(char* filename, IO_PARMS* IO)//2887d0
{
	HMDIDRIVER result;
	HMDIDRIVER hMdiDriver;
	AIL_DRIVER* ailDriver;

	uint8_t* fileBuffer = ReadFile_9DEA0(filename, nullptr);
	if (fileBuffer)
	{
		int fileLenght = GetFileLenght_9DE20(filename);
		ailDriver = AilInstallDriver_93010(fileBuffer, fileLenght);
		x_free((void*)fileBuffer);
		if (ailDriver)
		{
			hMdiDriver = InitAilDriver_A6FB0(ailDriver, IO);
			if (!hMdiDriver)
				AilUninstallDriver_93160(ailDriver);
			result = hMdiDriver;
		}
		else
		{
			result = nullptr;
		}
	}
	else
	{
		strcpy(textBuffer_181C90, "Driver file not found\n");
		result = nullptr;
	}
	return result;
}

//----- (000A78F0) --------------------------------------------------------
int32_t AilApiInstallMDIIni_A78F0(HMDIDRIVER* mdi, char* fileName) //2888f0
{
	AIL_INI ailIni;
	int result;
	if (AilReadIniFile_92190(&ailIni, fileName))
	{
		*mdi = AilInstakkMidiDriverFile_95850(ailIni.driver_path, &ailIni.IO);
		if (*mdi)
			result = 0;
		else
			result = 2;
	}
	else
	{
		qmemcpy(textBuffer_181C90, (void*)"Unable to open file MDI.INI\n", 29);
		result = 1;
	}
	return result;
}

//----- (000A7970) --------------------------------------------------------
int AilApiUninstallMdiDriver_A7970(HMDIDRIVER mdi)//288970
{
	return AilUninstallDriver_93160(mdi->drvr_0);
	return 0;
}

//----- (000A7990) --------------------------------------------------------
int32_t AilApiMdiDriverType_A7990(HMDIDRIVER mdi)//288990
{
	const char* oplExt = ".OPL";

	if (mdi->drvr_0->VHDR_4->driver_version_8 >= 0x112u)
	{
		if (!_stricmp(mdi->drvr_0->VHDR_4->dev_name, "Tandy 3-voice music"))
			return 3;
		if (!_stricmp(mdi->drvr_0->VHDR_4->dev_name, "IBM internal speaker music"))
			return 3;
	}
	if (!_stricmp(oplExt, ".AD"))
		return mdi->drvr_0->size_3 <= 0x5000u;
	if (!_stricmp(oplExt, ".OPL"))
		return 2;
	return 0;
}

//----- (000A7AA0) --------------------------------------------------------
void AilApiSetGTLFilenamePrefix_A7AA0(char* samplesPath)//288aa0
{
	aSamplesPath = std::string(samplesPath);
}

//----- (000A7B30) --------------------------------------------------------
HSEQUENCE AilApiAllocateSequenceHandle_A7B30(HMDIDRIVER mdi)//288b30
{
	HSEQUENCE hSequence;
	HSEQUENCE result = nullptr;
	int i;

	AilLock_91BD0();
	for (i = 0; i < mdi->n_sequences_7 && mdi->sequences_6[i].status_1 != 1; i++)
		;
	if (i == mdi->n_sequences_7)
	{
		qmemcpy(textBuffer_181C90, (void*)"Out of sequence handles\n", 25);
		AilUnlock_91BF0();
		result = nullptr;
	}
	else
	{
		hSequence = &mdi->sequences_6[i];
		hSequence->status_1 = 2;
		ResetSequenceState_A6370(hSequence);
		hSequence->EOS_10 = 0;
		AilUnlock_91BF0();
		result = hSequence;
	}
	return result;
}

//----- (000A7BF0) --------------------------------------------------------
void StopAndResetSequence_A7BF0(HSEQUENCE hSequence)//288bf0
{
	if (hSequence)
	{
		AilStopSequence_95DE0(hSequence);
		hSequence->status_1 = 1;
	}
}

const int maxLoopEvents = 10;
XmiLoopEvent actXmiLoopEvents[maxLoopEvents];
int foundXmiLoopEvents = 0;

//----- (000A7C20) --------------------------------------------------------
static int32_t AilApiInitSequence_A7C20(HSEQUENCE hSequence, uint8_t* start, int32_t sequence_num)//288c20
{
	if (!hSequence)
		return 0;
	hSequence->status_1 = 2;
	uint8_t* chunk = FindXmidiSequence_A50F0(start, sequence_num);
	if (!chunk)
	{
		strcpy(textBuffer_181C90, "Invalid XMIDI sequence\n");
		return 0;
	}
	uint8_t* end = chunk + SwapEndian32_A50A0(*(x_DWORD*)(chunk + 4)) + 8;
	chunk += 12;
	hSequence->TIMB_2 = nullptr;
	hSequence->RBRN_3 = nullptr;
	hSequence->EVNT_4 = nullptr;
	while (chunk < end)
	{
		if (!strncmp((const char*)chunk, "TIMB", 4))
			hSequence->TIMB_2 = chunk;
		if (!strncmp((const char*)chunk, "RBRN", 4))
			hSequence->RBRN_3 = chunk;
		if (!strncmp((const char*)chunk, "EVNT", 4))
			hSequence->EVNT_4 = chunk;
		chunk += SwapEndian32_A50A0(*(x_DWORD*)(chunk + 4)) + 8;
	}
	if (!hSequence->EVNT_4)
	{
		strcpy(textBuffer_181C90, "Invalid XMIDI sequence\n");
		return 0;
	}
	hSequence->ICA_6 = nullptr;
	hSequence->prefix_callback_7 = nullptr;
	hSequence->trigger_callback_8_32 = nullptr;
	hSequence->beat_callback_9 = nullptr;
	hSequence->EOS_10 = nullptr;
	hSequence->loop_count_11 = 1;
	RewindSequence_A6490(hSequence);
	hSequence->volume_14 = preference_181DAC[13];
	hSequence->volume_target_15 = preference_181DAC[13];
	hSequence->volume_period_17 = 0;
	hSequence->volume_accum_16 = 0;
	hSequence->tempo_percent_18 = 100;
	hSequence->tempo_target_19 = 100;
	hSequence->tempo_period_21 = 0;
	hSequence->tempo_accum_20 = 0;
	hSequence->tempo_error_22 = 0;
	if (!hSequence->TIMB_2)
		return 1;
	static uint8_t timbres_181EE0[0x200];
	memmove(timbres_181EE0, hSequence->TIMB_2, 0x200);
	uint16_t& count = *(uint16_t*)&timbres_181EE0[8];
	if (hSequence->driver_0->timbre_trap)
	{
		for (int i = 0; i < count;)
		{
			uint16_t timbre = *(uint16_t*)&timbres_181EE0[10 + 2 * i];
			if (!((int(*)(HMDIDRIVER, int, int))hSequence->driver_0->timbre_trap)(hSequence->driver_0, timbre >> 8, timbre & 0xFF))
			{
				i++;
				continue;
			}
			for (int j = i + 1; j < count; j++)
				*(uint16_t*)&timbres_181EE0[8 + 2 * j] = *(uint16_t*)&timbres_181EE0[10 + 2 * j];
			count--;
			if (timbres_181EE0[5] < 2)
				timbres_181EE0[4]--;
			timbres_181EE0[5] -= 2;
		}
	}
	if (!count)
		return 1;
	if (AilBackground_92160())
	{
		strcpy(textBuffer_181C90, "No timbres loaded\n");
		return -1;
	}
	VDI_CALL vdiOut = {};
	hSequence->driver_0->disable_5++;
	FlushMidiBuffer_A4EB0(hSequence->driver_0);
	memmove(hSequence->driver_0->DST_2->MIDI_data, timbres_181EE0, 0x200);
	AilCallDriver_91F70(hSequence->driver_0->drvr_0, 0x503, nullptr, &vdiOut);
	hSequence->driver_0->disable_5--;
	if (!vdiOut.AX)
	{
		sprintf(textBuffer_181C90, "Driver could not install timbre bank %u, patch %u\n", (vdiOut.BX >> 8) & 0xFF, vdiOut.BX & 0xFF);
		return -1;
	}
	return 1;
}

int32_t AilApiInitMusicSequence_A7C20(HSEQUENCE hSequence, void*  start, int32_t sequence_num, uint32_t track) {
	if (awe32Music)
	{
		std::lock_guard<std::recursive_mutex> lock(Awe32Mdi::Mutex());
		return AilApiInitSequence_A7C20(hSequence, (uint8_t*)start, sequence_num);
	}
	hSequence->loop_count_11 = 1;
	hSequence->volume_14 = preference_181DAC[13];
	hSequence->volume_target_15 = preference_181DAC[13];
	hSequence->volume_period_17 = 0;
	hSequence->volume_accum_16 = 0;
	hSequence->sequence_num = sequence_num;
	SOUND_init_MIDI_sequence(musicData_E3810, musicHeader_E3808, track - 1);
	if (track < 6)
		foundXmiLoopEvents = XMI_FindLoopEvents((char*)start, actXmiLoopEvents, maxLoopEvents);
	return 1;
}

//----- (000A8010) --------------------------------------------------------
void AilApiStartSequence_A8010(HSEQUENCE hSequence, uint32_t track)//289010
{
	if (awe32Music)
	{
		AilApiStartSequenceOrig_A8010(hSequence);
		return;
	}
	if (hSequence)
	{
		if (hSequence->status_1 != 1)
		{
			AilStopSequence_95DE0(hSequence);
			SOUND_start_sequence(track - 1);
			hSequence->status_1 = 4;
		}
	}
}

//----- (000A8010) --------------------------------------------------------
void AilApiStartSequenceOrig_A8010(HSEQUENCE hSequence)//289010
{
	std::lock_guard<std::recursive_mutex> lock(Awe32Mdi::Mutex());
	if (hSequence)
	{
		if (hSequence->status_1 != 1)
		{
			AilStopSequence_95DE0(hSequence);
			RewindSequence_A6490(hSequence);
			hSequence->status_1 = 4;
		}
	}
}

//----- (000A8050) --------------------------------------------------------
void AilApiStopSequence_A8050(HSEQUENCE hSequence)//289050
{
	if (awe32Music)
	{
		std::lock_guard<std::recursive_mutex> lock(Awe32Mdi::Mutex());
		if (!hSequence || hSequence->status_1 != 4)
			return;
		HMDIDRIVER mdi = hSequence->driver_0;
		hSequence->status_1 = 8;
		StopAllSequenceNotes_A5E50(hSequence);
		for (int i = 0; i < NUM_CHANS; i++)
		{
			int phys = hSequence->chan_map_37[i];
			if (hSequence->shadow_53.sus[i] >= 64)
				SendMidiChannelMessage_A4F10(mdi, phys | 0xB0, 64, 0);
			if (hSequence->shadow_53.c_prot[i] >= 64)
				mdi->lock[phys] = 0;
			if (hSequence->shadow_53.c_v_prot[i] >= 64)
				SendMidiChannelMessage_A4F10(mdi, phys | 0xB0, 112, 0);
			if (hSequence->shadow_53.c_lock[i] >= 64)
				AilReleaseChannel_980D0(mdi, phys + 1);
		}
		return;
	}
	if (hSequence)
	{
		if (hSequence->status_1 == 4)
		{
			hSequence->status_1 = 8;
			SOUND_stop_sequence(hSequence->sequence_num);
		}
	}
}

//----- (000A8180) --------------------------------------------------------
void AilApiResumeSequence_A8180(HSEQUENCE hSequence)//289180
{
	if (awe32Music)
	{
		std::lock_guard<std::recursive_mutex> lock(Awe32Mdi::Mutex());
		if (!hSequence || hSequence->status_1 != 8)
			return;
		for (int i = 0; i < NUM_CHANS; i++)
		{
			if (hSequence->shadow_53.c_lock[i] >= 64)
			{
				int channel = AilLockChannel_97F90(hSequence->driver_0) - 1;
				hSequence->chan_map_37[i] = channel == -1 ? i : channel;
			}
		}
		for (int i = 0; i < NUM_CHANS; i++)
			RestoreSequenceChannelState_A5FD0(hSequence, i);
		hSequence->status_1 = 4;
		return;
	}
	if (hSequence && hSequence->status_1 == 8)
	{
		hSequence->status_1 = 4;
		SOUND_resume_sequence(hSequence->sequence_num);
	}
}

//----- (000A8250) --------------------------------------------------------
void AilApiEndSequence_A8250(HSEQUENCE hSequence)//289250
{
	if (awe32Music)
	{
		std::lock_guard<std::recursive_mutex> lock(Awe32Mdi::Mutex());
		if (!hSequence || hSequence->status_1 == 1)
			return;
		AilStopSequence_95DE0(hSequence);
		hSequence->status_1 = 2;
		if (hSequence->EOS_10)
			((void(*)(HSEQUENCE))hSequence->EOS_10)(hSequence);
		return;
	}
	if (hSequence)
	{
		if (hSequence->status_1 != 1)
		{
			AilStopSequence_95DE0(hSequence);
			hSequence->status_1 = 2;
			SOUND_stop_sequence(hSequence->sequence_num);
		}
	}
}

//----- (000A8360) --------------------------------------------------------
void AilAPISetSequenceVolume_A8360(HSEQUENCE hSequence, int32_t volume, int32_t milliseconds)//289360
{
	std::unique_lock<std::recursive_mutex> lock(Awe32Mdi::Mutex(), std::defer_lock);
	if (awe32Music)
		lock.lock();
	if (hSequence)
	{
		hSequence->driver_0->disable_5++;
		hSequence->volume_target_15 = volume;
		if (hSequence->volume_14 == hSequence->volume_target_15)
		{
			hSequence->driver_0->disable_5--;
		}
		else
		{
			if (milliseconds)
			{
				hSequence->volume_period_17 = 1000 * milliseconds / abs(hSequence->volume_14 - hSequence->volume_target_15);
				hSequence->volume_accum_16 = 0;
			}
			else
			{
				hSequence->volume_14 = hSequence->volume_target_15;
			}
			RestoreSequenceVolumes_A64C0(hSequence);
			hSequence->driver_0->disable_5--;
		}
	}
}
// A0D1F: using guessed type x_DWORD abs(x_DWORD);

//----- (000A84D0) --------------------------------------------------------
void AilApiSetXMidiMasterVolume_A84D0(HMDIDRIVER mdi, int32_t master_volume)//2894d0
{
	std::lock_guard<std::recursive_mutex> lock(Awe32Mdi::Mutex());
	if (mdi->master_volume == master_volume)
		return;
	mdi->master_volume = master_volume;
	mdi->disable_5++;
	HSEQUENCE hSequence = mdi->sequences_6;
	for (uint32_t n = mdi->n_sequences_7; n; n--, hSequence++)
		if (hSequence->status_1 == 4)
			RestoreSequenceVolumes_A64C0(hSequence);
	mdi->disable_5--;
}

//----- (000A8410) --------------------------------------------------------
int AilApiSequenceStatus_A8410(HSEQUENCE hSequence)
{
	int result;

	if (hSequence)
		result = hSequence->status_1;
	else
		result = 0;
	return result;
}

//----- (000A8830) --------------------------------------------------------
void GetSequenceBeatPosition_A8830(HSEQUENCE hSequence, x_DWORD* beat, x_DWORD* measure)//289830
{
	if (hSequence)
	{
		hSequence->driver_0->disable_5++;
		int beatCount = hSequence->beat_count_23;
		int measureCount = hSequence->measure_count_24;
		int fraction = hSequence->beat_fraction_27;
		for (int i = 0; i < preference_181DAC[14]; i++)
		{
			fraction += hSequence->time_fraction_26;
			if (fraction >= hSequence->time_per_beat_28)
			{
				fraction -= hSequence->time_per_beat_28;
				if (++beatCount >= hSequence->time_numerator_25)
				{
					beatCount = 0;
					++measureCount;
				}
			}
		}
		if (measureCount < 0)
			measureCount = 0;
		if (measure)
			*measure = measureCount;
		if (beat)
			*beat = beatCount;
		hSequence->driver_0->disable_5--;
	}
}

//----- (000A8900) --------------------------------------------------------
void BranchToSequenceMarker_A8900(HSEQUENCE hSequence, int marker)//289900
{
	if (hSequence && hSequence->RBRN_3)
	{
		int count = *(int16_t*)&hSequence->RBRN_3[8];
		uint8_t* branches = hSequence->RBRN_3 + 10;
		int i;
		for (i = 0; i < count && *(uint16_t*)&branches[6 * i] != marker; i++)
			;
		if (i != count)
		{
			hSequence->EVNT_ptr_5 = (uint8_t*)hSequence->EVNT_4 + 8 + *(uint32_t*)&branches[6 * i + 2];
			hSequence->interval_count_12 = 0;
			if (!preference_181DAC[15])
			{
				for (int j = 0; j < FOR_NEST; j++)
					hSequence->FOR_loop_count_33[j] = -1;
			}
		}
	}
}

//----- (000A8A20) --------------------------------------------------------
void AilApiTriggerCallback_A8A20(HSEQUENCE hSequence, xCALLBACK callback)
{
	if (!hSequence)
		return;
	std::unique_lock<std::recursive_mutex> lock(Awe32Mdi::Mutex(), std::defer_lock);
	if (awe32Music)
		lock.lock();
	hSequence->trigger_callback_8_32 = callback;
}

//note-off of the queued notes of all sequences on a physical channel
static void NotesOffOnChannel(HMDIDRIVER mdi, int channel)
{
	HSEQUENCE hSequence = mdi->sequences_6;
	for (uint32_t n = mdi->n_sequences_7; n; n--, hSequence++)
	{
		if (hSequence->status_1 == 1)
			continue;
		for (int k = 0; k < MAX_NOTES; k++)
		{
			if (hSequence->note_chan[k] != -1 && hSequence->chan_map_37[hSequence->note_chan[k]] == channel)
			{
				SendSequenceMidiMessage_A5850(hSequence, hSequence->note_chan[k] | 0x80, hSequence->note_num[k], 0, 0);
				hSequence->note_chan[k] = -1;
			}
		}
	}
}

//----- (000A8BF0) --------------------------------------------------------
int AilApiLockChannel_A8BF0(MDI_DRIVER* mdi)//289bf0
{
	mdi->disable_5++;
	int best = -1;
	int fewest = 0x7FFFFFFF;
	for (int i = 8; i >= 1; i--)
	{
		if (i != 9 && mdi->lock[i] != 1 && mdi->lock[i] != 2 && mdi->notes[i] < fewest)
		{
			fewest = mdi->notes[i];
			best = i;
		}
	}
	if (best == -1)
	{
		for (int i = 8; i >= 1; i--)
		{
			if (i != 9 && mdi->lock[i] != 1 && mdi->notes[i] < fewest)
			{
				fewest = mdi->notes[i];
				best = i;
			}
		}
	}
	if (best == -1)
	{
		mdi->disable_5--;
		return 0;
	}
	SendMidiChannelMessage_A4F10(mdi, best | 0xB0, 64, 0);
	NotesOffOnChannel(mdi, best);
	mdi->state[best] = mdi->lock[best];
	mdi->lock[best] = 1;
	mdi->locker[best] = nullptr;
	mdi->owner[best] = mdi->user[best];
	mdi->disable_5--;
	return best + 1;
}

//----- (000A8EA0) --------------------------------------------------------
void ReleaseMidiChannel_A8EA0(HMDIDRIVER mdi, int a2)//289ea0
{
	int channel = a2 - 1;
	if (mdi->lock[channel] != 1)
		return;
	mdi->disable_5++;
	mdi->lock[channel] = mdi->state[channel];
	mdi->user[channel] = mdi->owner[channel];
	SendMidiChannelMessage_A4F10(mdi, channel | 0xB0, 64, 0);
	NotesOffOnChannel(mdi, channel);
	if (mdi->owner[channel] && mdi->owner[channel]->status_1 != 1)
		RestoreSequenceChannelState_A5FD0(mdi->owner[channel], channel);
	mdi->disable_5--;
}

//----- (000A9080) --------------------------------------------------------
void MapSequenceChannel_A9080(HSEQUENCE sequence, int a2, int a3)//28a080
{
	if (sequence)
	{
		sequence->chan_map_37[a2 - 1] = a3 - 1;
		if (sequence->driver_0->lock[a3 - 1] == 1 && sequence->driver_0->locker[a3 - 1] != sequence)
			sequence->driver_0->locker[a3 - 1] = sequence;
	}
}

//----- (000A9140) --------------------------------------------------------
void AilAPISendChannelVoiceMessage_A9140(HMDIDRIVER mdi, HSEQUENCE hSequence, int32_t status, int32_t data_1, int32_t data_2)//28a140
{
	if (!awe32Music)
		return;
	std::lock_guard<std::recursive_mutex> lock(Awe32Mdi::Mutex());
	mdi->disable_5++;
	if (hSequence)
	{
		SendSequenceMidiMessage_A5850(hSequence, status, data_1, data_2, 0);
	}
	else
	{
		if ((status & 0xF0) == 0xB0 && data_1 == 7)
		{
			data_2 = data_2 * mdi->master_volume / 127;
			if (data_2 > 127)
				data_2 = 127;
			if (data_2 < 0)
				data_2 = 0;
		}
		if (!mdi->event_trap || !((int(*)(HMDIDRIVER, HSEQUENCE, int, int, int))mdi->event_trap)(mdi, nullptr, status, data_1, data_2))
			SendMidiChannelMessage_A4F10(mdi, status, data_1, data_2);
	}
	FlushMidiBuffer_A4EB0(mdi);
	mdi->disable_5--;
}

IO_PARMS* AilGetIoEnvironment_92ED0(AIL_DRIVER* drvr)
{
	IO_PARMS* result; // [esp+Ch] [ebp-4h]

	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_get_IO_environment(0x%X)\n", drvr);
	result = AilApiGetIoEnvironment_9EB60(drvr);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = 0x%X\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00093010) --------------------------------------------------------
AIL_DRIVER* AilInstallDriver_93010(uint8_t* driver_image, int32_t n_bytes)//274010
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_install_driver(0x%X,%u)\n", driver_image, n_bytes);
	AIL_DRIVER* result = AilApiInstallDriver_9E720(driver_image, n_bytes);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = 0x%X\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00093160) --------------------------------------------------------
int AilUninstallDriver_93160(AIL_DRIVER* drvr)
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_uninstall_driver(0x%X)\n", drvr);
	int result = AilApiUninstallDriver_9EA60(drvr);
	--ailIndent_181C04;
	return result;
}

//----- (000931F0) --------------------------------------------------------
int AilInstallDigIni_931F0(HDIGDRIVER* dig, char* digPath)//2741f0
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_install_DIG_INI(0x%X)\n", dig);
	int result = AilApiInstallDigINI_A3720(dig, digPath);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = %d\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00098B2C) --------------------------------------------------------
__int16 ReadBits_98B2C(unsigned __int8 a1, int a2)//180804 279b2c
{
	unsigned __int8 v2;
	unsigned __int16 v3;
	unsigned __int16 v4;
	char v5;
	__int16 v7;

	v2 = a1;
	v3 = bitBuffer2_E3B4E;
	v4 = bitBuffer_E3B4C;
	v7 = v4 & ((1 << v2) - 1);
	v5 = bitCount_E3B51 - v2;
	if (bitCount_E3B51 < v2)
	{
		v4 = __ROR2__(bitBuffer2_E3B4E & ((1 << bitCount_E3B51) - 1), bitCount_E3B51) |
			((unsigned __int16)bitBuffer_E3B4C >> bitCount_E3B51);
		v3 = *(x_WORD*)(a2 + 2);
		v2 -= bitCount_E3B51;
		v5 = 16 - v2;
	}
	bitBuffer2_E3B4E = v3 >> v2;
	bitBuffer_E3B4C = __ROR2__(v3 & ((1 << v2) - 1), v2) | (v4 >> v2);
	bitCount_E3B51 = v5;
	return v7;
}

bool DebugSoundTimer_916F0()
{
	AilApiLock_A0EEC();
	time_t timer = ailDebugTimer_181C0C;
	struct tm* timeptr = ailDebugTime_181C08;
	AilApiUnlock_A0EF9();
	if (ailIndent_181C04 == 1)
	{
		dbgfprintf(ailDebufFile_181BF0, "[%.02u:%.02u:%.02u.%.02u] ", ailDebugHours_181BFC, timer, timeptr, ailDebugHundredths_181C10);
	}
	else
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
	}
	for (int j = 1; j < ailIndent_181C04; j++)
		dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
	return true;
}

//----- (0009E2B0) --------------------------------------------------------
int StrToInt(const char* text, int maxDigits)
{
	int value = 0;
	int sign = 1;
	for (int i = 0; strlen(text) > i; i++)
	{
		if (text[i] == '-')
		{
			sign = -sign;
		}
		else if (!(IsTable[text[i] + 1] & 2))
		{
			int j;
			for (j = 0; j < maxDigits; j++)
			{
				if (x_toupper(text[i]) == hexDigits_D3450[j])
				{
					value = maxDigits * value + j;
					break;
				}
			}
			if (j == maxDigits)
				break;
		}
	}
	return sign * value;
}

//----- (0009D4D0) --------------------------------------------------------
signed int AllocMem_9D4D0(int size16, uint8_t** buffer, uint32_t* offset, uint32_t* selector)//27e4d0
{
	uint8_t* locBuffer;

	locBuffer = (uint8_t*)Malloc_83D70(16 * size16);
	if (locBuffer == nullptr)
		return 0;
	*offset = 0;//(int)v6 >> 4 << 16;//fixed - remove segment
	*buffer = locBuffer;
	*selector = 1232;
	return 1;
}

//----- (0009D560) --------------------------------------------------------
void FreeMem_9D560(uint8_t* a1)//27e560
{
	FreeMem_83E80(a1);
}

//----- (00091F20) --------------------------------------------------------
unsigned int SaveInterruptFlags_91F20()
{
	return GetCallerEflags_A1520();
}

void AIL_fix() {
	myprintf("Unsupported sound call");
	exit(0);
};

//----- (0009F110) --------------------------------------------------------
signed __int64 DpmiRealMalloc_9F110(int a1)//dpmi_real_malloc see: https://github.com/videogamepreservation/descent2/blob/master/SOURCE/BIOS/DPMI.C
{
	//the selector of the block is its real mode segment
	return __PAIR__((uint32_t)SOUND_DosRealAlloc(a1), 0);
}

//----- (0009F170) --------------------------------------------------------
int DpmiRealFree_9F170(int  /*a1*/, unsigned __int16 a2)//dpmi_real_free see: https://github.com/videogamepreservation/descent2/blob/master/SOURCE/BIOS/DPMI.C
{
	SOUND_DosRealFree(a2);
	return 0;
}

//----- (0009F1D0) --------------------------------------------------------
int DpmiSegmentToDescriptor_9F1D0(int a1)//see: https://www.delorie.com/djgpp/doc/dpmi/api/310002.html
{
	return (unsigned __int16)a1;
}

//----- (0009F220) --------------------------------------------------------
int DpmiLockLinearMemory_9F220(int a1)//serial_dpmi_lock_linear_memory/serial_dpmi_unlock_linear_memory see:https://github.com/kstenerud/DOS-Serial-Library/blob/master/serial.c
{
	return (unsigned __int16)a1;
}

//----- (0008EAD0) --------------------------------------------------------
bool InitMusicBank_8EAD0(int channel)//26fad0
{
	int16_t driverarray[4];
	FILE* filehandle;
	int datapos;
	int finaldrivernumber = 0;
	int filelenght;
	int channellplus;
	char musicPath[MAX_PATH];
	if (!musicAble_E37FC)
		return false;
	StopMusic_8E020();

	sprintf(musicPath, "%s/SOUND/MUSIC.DAT", cdDataPath.c_str());
	filehandle = DataFileIO::CreateOrOpenFile(musicPath, 512);
	if (!filehandle)
		return false;
	DataFileIO::Seek(filehandle, 0, 2);
	filelenght = myftell(filehandle);
	DataFileIO::Seek(filehandle, filelenght - 4, 0);
	DataFileIO::Read(filehandle, (uint8_t*)&datapos, 4);
	DataFileIO::Seek(filehandle, datapos, 0);
	DataFileIO::Read(filehandle, (uint8_t*)driverarray, 8);
	channellplus = channel + 1;

	switch (musicDriverType_180C84)
	{
		case 'g':
		case 'G':
			finaldrivernumber = 0;
			break;
		case 'r':
		case 'R':
			finaldrivernumber = 1;
			break;
		case 'f':
		case 'F':
			finaldrivernumber = 2;
			break;
		case 'w':
		case 'W':
			finaldrivernumber = 3;
			break;
	}

	if (channellplus <= driverarray[finaldrivernumber])
	{
		DataFileIO::Seek(filehandle, (channellplus - 1) << 6, 1);
		if (awe32Music && awe32GmIntroMusic && finaldrivernumber == 3)
			LoadGmMusicBank(filehandle);
		if (!LoadMusicTrack(filehandle, finaldrivernumber))
		{
			DataFileIO::Close(filehandle);
			return true;
		}
		DataFileIO::Close(filehandle);
		return false;
	}
	DataFileIO::Close(filehandle);
	return true;
}

//----- (0008EC90) --------------------------------------------------------
void GetMusicSequenceCount()//26fc90 // set index
{
	if (musicHeader_E3808 && musicData_E3810)
	{
		for (m_iNumberOfTracks = 0; m_iNumberOfTracks < countOfMusicTracks_E380C; m_iNumberOfTracks++)
		{
			uint8_t* zero_pointer = 0;
			musicHeader_E3808->trackTable_8.track_10[m_iNumberOfTracks].xmiData_0 = &musicData_E3810[musicHeader_E3808->trackTable_8.track_10[m_iNumberOfTracks].xmiData_0 - zero_pointer];
		}
	}
}

//----- (0008ED00) --------------------------------------------------------
bool LoadMusicTrack(FILE* filehandle, uint8_t drivernumber)//26fd00
{
	type_v8 headerx[4];
	int rncsize;

	myftell(filehandle);
	DataFileIO::Read(filehandle, (uint8_t*)headerx, 64);
	if (headerx[drivernumber].dataOffset_4 == -1)
		return false;
	if (musicData_E3810)
	{
		FreeMem_83E80(musicData_E3810);
		musicAble_E37FC = false;
	}
	if (musicHeader_E3808)
	{
		FreeMem_83E80((uint8_t*)musicHeader_E3808);
		musicAble_E37FC = false;
	}
	musicData_E3810 = (uint8_t*)Malloc_83CD0(headerx[drivernumber].size_12);
	if (!musicData_E3810)
		return false;
	musicHeader_E3808 = (type_E3808_music_header*)Malloc_83CD0(sizeof(type_E3808_music_header));
	if (!musicHeader_E3808)
	{
		FreeMem_83E80(musicData_E3810);
		return false;
	}

	//64xbit fix
	shadow_type_E3808_music_header * shadow_str_E3808_music_header = (shadow_type_E3808_music_header*)Malloc_83CD0(sizeof(shadow_type_E3808_music_header));
	if (!shadow_str_E3808_music_header)
	{
		FreeMem_83E80((uint8_t*)shadow_str_E3808_music_header);
		return false;
	}
	//64xbit fix
	
	countOfMusicTracks_E380C = (headerx[drivernumber].sizeBytes_8) / sizeof(sub2type_E37A0_sound_buffer2);
	DataFileIO::Seek(filehandle, headerx[drivernumber].dataOffset_4, 0);
	DataFileIO::Read(filehandle, musicData_E3810, 8);
	if (musicData_E3810[0] == 'R' && musicData_E3810[1] == 'N' && musicData_E3810[2] == 'C')//RNC
	{
		rncsize = musicData_E3810[4];
		rncsize <<= 8;
		rncsize += musicData_E3810[5];
		rncsize <<= 8;
		rncsize += musicData_E3810[6];
		rncsize <<= 8;
		rncsize += musicData_E3810[7];
		DataFileIO::Read(filehandle, (uint8_t*)&musicData_E3810[8], rncsize - 8);
		DataFileRNC::Decompress(musicData_E3810, musicData_E3810);
	}
	else
	{
		DataFileIO::Read(filehandle, (uint8_t*)&musicData_E3810[8], headerx[drivernumber].size_12 - 8);
	}
	DataFileIO::Seek(filehandle, headerx[drivernumber].headerOffset_0, 0);

	//64x fix shadow_str_E3808_music_header
	DataFileIO::Read(filehandle, (uint8_t*)shadow_str_E3808_music_header, 8);
	if (shadow_str_E3808_music_header->byte_0 == 'R' && shadow_str_E3808_music_header->byte_1 == 'N' && shadow_str_E3808_music_header->byte_2 == 'C')//RNC
	{
		rncsize = shadow_str_E3808_music_header->byte_4;
		rncsize <<= 8;
		rncsize += shadow_str_E3808_music_header->byte_5;
		rncsize <<= 8;
		rncsize += shadow_str_E3808_music_header->byte_6;
		rncsize <<= 8;
		rncsize += shadow_str_E3808_music_header->byte_7;
		DataFileIO::Read(filehandle, (uint8_t*)(&shadow_str_E3808_music_header->str_8), rncsize - 8);
		DataFileRNC::Decompress((uint8_t*)shadow_str_E3808_music_header, (uint8_t*)shadow_str_E3808_music_header);
	}
	else
	{
		DataFileIO::Read(filehandle, (uint8_t*)(&shadow_str_E3808_music_header->str_8), headerx[drivernumber].sizeBytes_8 - 8);
	}
	musicHeader_E3808->byte_0 = shadow_str_E3808_music_header->byte_0;
	musicHeader_E3808->byte_1 = shadow_str_E3808_music_header->byte_1;
	musicHeader_E3808->byte_2 = shadow_str_E3808_music_header->byte_2;
	musicHeader_E3808->byte_3 = shadow_str_E3808_music_header->byte_3;
	musicHeader_E3808->byte_4 = shadow_str_E3808_music_header->byte_4;
	musicHeader_E3808->byte_5 = shadow_str_E3808_music_header->byte_5;
	musicHeader_E3808->byte_6 = shadow_str_E3808_music_header->byte_6;
	musicHeader_E3808->byte_7 = shadow_str_E3808_music_header->byte_7;
	for (int i = 0; i < 10; i++)
		musicHeader_E3808->trackTable_8.stub[i] = shadow_str_E3808_music_header->str_8.stub[i];
	for (int i = 0; i < 6; i++)
	{
		musicHeader_E3808->trackTable_8.track_10[i].xmiData_0 = shadow_str_E3808_music_header->str_8.track_10[i].xmiData_0 + Zero_pointer;
		for (int j = 0; j < 4; j++)
			musicHeader_E3808->trackTable_8.track_10[i].stub_4[j] = shadow_str_E3808_music_header->str_8.track_10[i].stub_4[j];
		musicHeader_E3808->trackTable_8.track_10[i].xmiSize_8 = shadow_str_E3808_music_header->str_8.track_10[i].xmiSize_8;
		musicHeader_E3808->trackTable_8.track_10[i].word_12 = shadow_str_E3808_music_header->str_8.track_10[i].word_12;
		for (int j = 0; j < 18; j++)
			musicHeader_E3808->trackTable_8.track_10[i].filename_14[j] = shadow_str_E3808_music_header->str_8.track_10[i].filename_14[j];
	}
	for (int i = 0; i < 14; i++)
		musicHeader_E3808->trackTable_8.stubb[i] = shadow_str_E3808_music_header->str_8.stubb[i];
	FreeMem_83E80((uint8_t*)shadow_str_E3808_music_header);
	//64x fix
	GetMusicSequenceCount();

	for (int i = 1; i <= m_iNumberOfTracks; i++)//2b4804
		AilInitSequence_95C00(m_hMusicSequence_180C78, musicHeader_E3808->trackTable_8.track_10[i-1].xmiData_0, 0, i);
	musicAble_E37FC = true;
	return true;
}

//----- (0008F0AB) --------------------------------------------------------
int ReadIntoFileBuffer_8F0AB(FILE* a1, /*int a2,*/ int a3)//26f0ab
{
	int result = DataFileIO::Read(a1, (uint8_t*)fileReadBuffer_E387C, a3);
	x_DWORD_E3880 = fileReadBuffer_E387C;
	x_DWORD_E3884 = result;
	x_DWORD_E3888 = 0;
	return result;
}

//----- (0008F100) --------------------------------------------------------
void PlaySample_8F100(uint32_t flags, int16_t wavIndex, int volume, int volumePan, uint16_t playRate, int8_t loopCount, uint8_t playType)//270100
{
	bool foundExisting = false; // [esp+0h] [ebp-18h]

	HSAMPLE* ptrExistingStoppedSample = nullptr;
	HSAMPLE* ptrExistingPlayingSample = nullptr;

	if (!soundAble_E3798
		|| !soundActive_E3799
		|| wavIndex > (signed int)MaxLoadedWavIndex_180B50
		|| !_stricmp((const char*)&soundIndex_E37A0->soundBank_8.wavs_10[wavIndex].filename_0, "null.wav"))
	{
		return;
	}

	switch (playType)
	{
	case AlwaysPlaySample:
	{
		//Get first stopped buffer place (if available)
		for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
		{
			if (AilSampleStatus_94010(SoundBuffer3_180750[i]) == AilSampleStopped)
			{
				ptrExistingStoppedSample = &SoundBuffer3_180750[i];
				ptrExistingPlayingSample = nullptr;
				break;
			}
		}
		break;
	}
	case IfNotPlayingPlaySample:
	{
		//Look for existing playing sound using flags, id and not stopped
		for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
		{
			if (SoundBuffer3_180750[i]->flags_14 == flags && SoundBuffer3_180750[i]->id_9 == wavIndex && AilSampleStatus_94010(SoundBuffer3_180750[i]) != AilSampleStopped)
			{
				ptrExistingPlayingSample = &SoundBuffer3_180750[i];
				break;
			}
		}
		if (!ptrExistingPlayingSample)
		{
			//Nothing found, get first stopped buffer place (if available)
			for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
			{
				if (AilSampleStatus_94010(SoundBuffer3_180750[i]) == AilSampleStopped)
				{
					ptrExistingStoppedSample = &SoundBuffer3_180750[i];
					break;
				}
			}
		}
		break;
	}
	case RestartOrIfNotExistingPlaySample:
	{
		//Get by flag and Id, regardless of status
		foundExisting = false;
		for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
		{
			if (SoundBuffer3_180750[i]->flags_14 == flags && SoundBuffer3_180750[i]->id_9 == wavIndex)
			{
				ptrExistingStoppedSample = &SoundBuffer3_180750[i];
				ptrExistingPlayingSample = nullptr;
				foundExisting = true;
				break;
			}
		}
		//Nothing found, get first stopped buffer place (if available)
		if (!foundExisting)
		{
			for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
			{
				if (AilSampleStatus_94010(SoundBuffer3_180750[i]) == AilSampleStopped)
				{
					ptrExistingStoppedSample = &SoundBuffer3_180750[i];
					ptrExistingPlayingSample = nullptr;
					break;
				}
			}
		}
		break;
	}
	}

	//No existing stopped or existing playing
	if (ptrExistingStoppedSample == nullptr || ptrExistingPlayingSample)
		return;

	if (!foundExisting)
	{
		//Initialize new from wavs
		AilInitSample_93830(*ptrExistingStoppedSample);
		if (debug_first_sound) {
			uint8_t* debug_sound_buff = soundIndex_E37A0->soundBank_8.wavs_10[wavIndex].wavData_18;
			Logger->trace("PlaySample_8F100:buff:");
			for (int i = 0; i < 100; i++)
				Logger->trace("{}", debug_sound_buff[i]);
		}
		AilSetSampleFile_938C0(*ptrExistingStoppedSample, soundIndex_E37A0->soundBank_8.wavs_10[wavIndex].wavData_18, 1);
	}
	AilSetSampleVolume_93E30(*ptrExistingStoppedSample, volume);
	AilSetSampleVolumePan_93ED0(*ptrExistingStoppedSample, volumePan);
	AilSetSamplePlaybackRate_93D90(*ptrExistingStoppedSample, soundFrequence_E37BC * playRate / 100);
	AilSetSampleLoopCount_93F70(*ptrExistingStoppedSample, loopCount);

	if (debug_first_sound) {
		Logger->trace("PlaySample_8F100:44mhz:");
		Logger->trace("PlaySample_8F100:rate:{}", (*ptrExistingStoppedSample)->playback_rate_15);
	}

	(*ptrExistingStoppedSample)->id2_19 = wavIndex;
	AilStartSample_93B50(*ptrExistingStoppedSample);
	(*ptrExistingStoppedSample)->flags_14 = flags;
	(*ptrExistingStoppedSample)->id_9 = wavIndex;
	(*ptrExistingStoppedSample)->vol_scale_18[0][0] = wavIndex;
	(*ptrExistingStoppedSample)->status_1 = AilSampleStarted;
	(*ptrExistingStoppedSample)->volume_16 = volume;
	(*ptrExistingStoppedSample)->len_4_5[1] = volumePan;
	(*ptrExistingStoppedSample)->vol_scale_18[0][2] = 0;
	(*ptrExistingStoppedSample)->vol_scale_18[0][3] = 0;
}

void UpdatePlayingSampleStatus_8F710(int flags, __int16 wavIndex, int targetVolume, unsigned __int8 timerDurationMultiplier, char volScale)//270710
{
	if (soundAble_E3798 && soundActive_E3799 && wavIndex <= MaxLoadedWavIndex_180B50)
	{
		for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
		{
			if (SoundBuffer3_180750[i]->flags_14 == flags && SoundBuffer3_180750[i]->id_9 == wavIndex && AilSampleStatus_94010(SoundBuffer3_180750[i]) != AilSampleStopped)
			{
				if (targetVolume > 127)
					targetVolume = 127;
				if (targetVolume != SoundBuffer3_180750[i]->target_volume_6)
				{
					SoundBuffer3_180750[i]->vol_scale_18[0][2] = 0;
					SoundBuffer3_180750[i]->target_volume_6 = targetVolume;
					SoundBuffer3_180750[i]->vol_scale_18[0][3] = volScale;

					if (targetVolume > SoundBuffer3_180750[i]->status_1)
						SoundBuffer3_180750[i]->vol_scale_18[0][2] = 1;
					else
						SoundBuffer3_180750[i]->vol_scale_18[0][2] = 2;

					if (!TimerFadeSamples_E388D)
					{

						TimerFadeSamples_E388D = true;
						if (timerDurationMultiplier <= 4u)
						{
							TimerIdx_180CA0 = AilRegisterTimer_92600(FadeSamples_8F4B0);
							AilSetTimerFrequency_92930(TimerIdx_180CA0, 30 * timerDurationMultiplier);
							AilStartTimer_92BA0(TimerIdx_180CA0);
						}
					}
				}
				return;
			}
		}
	}
}

uint32_t FadeWarMusic_99830(uint32_t interval)
{

	unsigned __int8 i; // [esp+4h] [ebp-4h]

	if (musicAble_E37FC && musicActive_E37FD && songCurrentlyPlaying_E3802 && AilSequenceStatus_96170(m_hMusicSequence_180C78) != 2)
	{
		if (warMusicVolume_E3816 == 127 && warMusicFadeState_E3817 == 2)
		{
			AilReleaseTimer_92DC0(MusicTimerIdx_180C80);
			warMusicFading_E3818 = 0;
		}
		if (!warMusicVolume_E3816 && warMusicFadeState_E3817 == 1)
		{
			AilReleaseTimer_92DC0(MusicTimerIdx_180C80);
			warMusicFading_E3818 = 0;
		}
		if (warMusicFading_E3818)
		{
			warMusicVolume_E3816 += warMusicFadeStep_E381A;

			if (awe32Music)
			{
				for (i = 0; i < 0x10u; ++i)
				{
					if (byte_180C90[i])
						AilSendChannelVoiceMessage_98360(hMdiMusicDriver_180C7C, m_hMusicSequence_180C78, i | 0xB0, 11, (unsigned __int8)warMusicVolume_E3816);
				}
			}
			else
				WarMusicSetVolume(warMusicVolume_E3816);
		}
	}
	else
	{
		AilReleaseTimer_92DC0(MusicTimerIdx_180C80);
		warMusicFading_E3818 = 0;
		warMusicFadeState_E3817 = 1;
		warMusicVolume_E3816 = 0;
		warMusicFadeStep_E381A = -1;
	}
	return interval;
}

uint32_t FadeSamples_8F4B0(uint32_t interval)
{
	if (TimerFadeSamples_E388D)
	{
		for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
		{
			if (SoundBuffer3_180750[i]->loop_count_12 == 0)
				continue;

			if (SoundBuffer3_180750[i]->volume_16 != SoundBuffer3_180750[i]->target_volume_6)
			{
				int change = 1;

				if (SoundBuffer3_180750[i]->volume_16 > SoundBuffer3_180750[i]->target_volume_6)
					change = -1;

				if (SoundBuffer3_180750[i]->volume_16 + change > 127)
					SetSampleVolume_A3B40(SoundBuffer3_180750[i], 127);
				if (SoundBuffer3_180750[i]->volume_16 + change < 0)
					SetSampleVolume_A3B40(SoundBuffer3_180750[i], 0);
				else
					SetSampleVolume_A3B40(SoundBuffer3_180750[i], SoundBuffer3_180750[i]->volume_16 + change);

				AilSetSampleVolume_93E30(SoundBuffer3_180750[i], SoundBuffer3_180750[i]->volume_16);
			}
		}
	}
	return interval;
}

uint32_t SimpleTimer_46820(uint32_t interval)//227820
{
	GameTimerTurn_17DB54++;
	return interval;
}

//----- (0008F850) --------------------------------------------------------
int32_t StopTimer_8F850(uint32_t interval)
{
	if (TimerFadeSamples_E388D)
	{
		AilReleaseTimer_92DC0(TimerIdx_180CA0);
		TimerFadeSamples_E388D = false;
		for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
		{
			SoundBuffer3_180750[i]->vol_scale_18[0][2] = 0;
			SoundBuffer3_180750[i]->vol_scale_18[0][3] = 0;
		}
	}
	return 0;
}

void SetSamplePositionFromPlayer(uint32_t flags, int16_t wavIndex, axis_3d_32 entityPosition)
{
	int16_t rotationIndex = world_D41A0.players_0x2BDE[world_D41A0.LevelIndex_0xc].ActPlayerIndex_0x00e_2BDE_11244 + 1;
	axis_4d rotData = world_D41A0.players_0x2BDE[world_D41A0.LevelIndex_0xc].positions_0x1d1_2BDE_11695[rotationIndex].rotation__2BDE_11701;
	auto playerYawDeg = Maths::ConvertYawToDegrees(rotData.yaw);
	auto rotatedCoords = Maths::RotateZ({ (float)entityPosition.x, (float)entityPosition.y, (float)entityPosition.z }, -playerYawDeg);
	float angleDeg = Maths::MeasureYawAngleDegrees(rotatedCoords);

	float dinstancePercent = (float)Maths::DistanceSquaredXYFromZero(&entityPosition) / (float)MaxSoundDistance;
	if (dinstancePercent > 1)
		dinstancePercent = 1;

	if (soundAble_E3798 && soundActive_E3799)
	{
		for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
		{
			if (SoundBuffer3_180750[i]->flags_14 == flags && SoundBuffer3_180750[i]->id_9 == wavIndex && AilSampleStatus_94010(SoundBuffer3_180750[i]) != AilSampleStopped)
			{
				SetSamplePosition(SoundBuffer3_180750[i], (int16_t)angleDeg, (uint8_t)(255 * dinstancePercent));
				return;
			}
		}
	}
}

//----- (0008F420) --------------------------------------------------------
void AilEndSamplePlayingByIndex_8F420(int flags, __int16 wavIndex)//270420
{
	if (soundAble_E3798 && soundActive_E3799)
	{
		for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
		{
			if (SoundBuffer3_180750[i]->flags_14 == flags && SoundBuffer3_180750[i]->vol_scale_18[0][0] == wavIndex && AilSampleStatus_94010(SoundBuffer3_180750[i]) != 2)
			{
				AilEndSample_93D00(SoundBuffer3_180750[i]);
				return;
			}
		}
	}
}

bool IsSamplePlaying(int flags, int16_t wavIndex) // the same search as 270420
{
	if (soundAble_E3798 && soundActive_E3799)
		for (int i = 0; i < SoundBuffer3EndIdx_180B4C; i++)
			if (SoundBuffer3_180750[i]->flags_14 == flags && SoundBuffer3_180750[i]->vol_scale_18[0][0] == wavIndex && AilSampleStatus_94010(SoundBuffer3_180750[i]) != 2)
				return true;
	return false;
}

//----- (00091F70) --------------------------------------------------------
int32_t AilCallDriver_91F70(AIL_DRIVER* drvr, int32_t fn, VDI_CALL* in, VDI_CALL* out)//272f70
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_call_driver(0x%X,0x%X,0x%X,0x%X)\n", drvr, fn, in, out);
	int result = AilApiCallDriver_A158B(drvr, fn, in, out);
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i = 0; i < 14; i++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int j = 1; j < ailIndent_181C04; j++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = %d\n", result);
	}
	--ailIndent_181C04;
	return result;
}

//----- (000920D0) --------------------------------------------------------
void AilDelay_920D0(int delay)//AIL_delay
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_delay(%d)\n", delay);
	AilApiDelay_A1665(delay);
	--ailIndent_181C04;
}

//----- (00092190) --------------------------------------------------------
bool AilReadIniFile_92190(AIL_INI* INI, char* filename)//273190
{
	++ailIndent_181C04;
	if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2() && DebugSoundTimer_916F0())
		dbgfprintf(ailDebufFile_181BF0, "AIL_API_read_INI(0x%X,%s)\n", INI, filename);
	bool result = AilApiReadIni_9E3A0(INI, filename);
	if (result)
	{
		if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
		{
			for (int i = 0; i < 14; i++)
				dbgfprintf(ailDebufFile_181BF0, " \0");
			for (int j = 1; j < ailIndent_181C04; j++)
				dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
			dbgfprintf(ailDebufFile_181BF0, "Driver = %s\n", INI->driver_name);
			for (int k = 0; k < 14; k++)
				dbgfprintf(ailDebufFile_181BF0, " \0");
			for (int l = 1; l < ailIndent_181C04; l++)
				dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
			dbgfprintf(ailDebufFile_181BF0, "Device = %s\n", INI->device_name);
			for (int m = 0; m < 14; m++)
				dbgfprintf(ailDebufFile_181BF0, " \0");
			for (int n = 1; n < ailIndent_181C04; n++)
				dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
			dbgfprintf(ailDebufFile_181BF0, "IO     = %X\n", INI->IO.IO);//*(signed __int16 *)(a1 + 256)
			for (int ii = 0; ii < 14; ii++)
				dbgfprintf(ailDebufFile_181BF0, " \0");
			for (int jj = 1; jj < ailIndent_181C04; jj++)
				dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
			dbgfprintf(ailDebufFile_181BF0, "IRQ    = %d\n", INI->IO.IRQ);//*(signed __int16 *)(a1 + 258)
			for (int kk = 0; kk < 14; kk++)
				dbgfprintf(ailDebufFile_181BF0, " \0");
			for (int ll = 1; ll < ailIndent_181C04; ll++)
				dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
			dbgfprintf(ailDebufFile_181BF0, "DMA_8  = %d\n", INI->IO.DMA_8_bit);//*(signed __int16 *)(a1 + 260)
			for (int mm = 0; mm < 14; mm++)
				dbgfprintf(ailDebufFile_181BF0, " \0");
			for (int nn = 1; nn < ailIndent_181C04; nn++)
				dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
			dbgfprintf(ailDebufFile_181BF0, "DMA_16 = %d\n", INI->IO.DMA_16_bit);//*(signed __int16 *)(a1 + 262)
		}
	}
	else if (ailDebugEnabled_181BF4 && (ailIndent_181C04 == 1 || ailDebugAll_181BF8) && !AilApiBackground_A16A2())
	{
		for (int i1 = 0; i1 < 14; i1++)
			dbgfprintf(ailDebufFile_181BF0, " \0");
		for (int i2 = 1; i2 < ailIndent_181C04; i2++)
			dbgfprintf(ailDebufFile_181BF0, "\0xfa\0");
		dbgfprintf(ailDebufFile_181BF0, "Result = %u\n", 0);
	}
	--ailIndent_181C04;
	return result;
}

//----- (00099970) --------------------------------------------------------
void UpdateMusic_99970(char a1, unsigned __int8 a2)//27a970
{
	if (UpdateMusicTimer_E3819 && musicAble_E37FC && musicActive_E37FD && songCurrentlyPlaying_E3802 && AilSequenceStatus_96170(m_hMusicSequence_180C78) != 2 && warMusicFadeState_E3817 != a1)
	{
		if (warMusicFading_E3818)
			AilReleaseTimer_92DC0(MusicTimerIdx_180C80);
		warMusicFadeState_E3817 = a1;
		warMusicFadeStep_E381A = -warMusicFadeStep_E381A;
		warMusicFading_E3818 = 1;
		if (a2 <= 4u && a2 >= 1u)
		{
			MusicTimerIdx_180C80 = AilRegisterTimer_92600(FadeWarMusic_99830);
			AilSetTimerFrequency_92930(MusicTimerIdx_180C80, 30 * a2);
			AilStartTimer_92BA0(MusicTimerIdx_180C80);
		}
		else
		{
			MusicTimerIdx_180C80 = AilRegisterTimer_92600(FadeWarMusic_99830);
			AilSetTimerFrequency_92930(MusicTimerIdx_180C80, 30);
			AilStartTimer_92BA0(MusicTimerIdx_180C80);
		}
	}
}

//----- (00099E8E) --------------------------------------------------------
signed int StringToLong_99E8E(char* a1, char** a2, signed int a3, int a4)//27ae8e // some for VR?
{
	signed int v4; // edi
	char* i; // ebx
	signed int result; // eax
	unsigned __int8 v8; // cl
	unsigned int v9; // esi
	int v10; // eax
	unsigned int v11; // edx
	char* v12; // [esp+0h] [ebp-1Ch]
	char v13; // [esp+4h] [ebp-18h]
	unsigned __int8 v14; // [esp+8h] [ebp-14h]

	v4 = a3;
	if (a2)
		*a2 = a1;
	for (i = a1; IsTable[(unsigned __int8)(*i + 1)] & 2; i++)
		;
	v14 = *i;
	if (*i == '+' || *i == '-')
		++i;
	if (!a3)
	{
		if (*i != '0' || (i[1] != 'x' && i[1] != 'X'))
		{
			if (*i == '0')
				v4 = 8;
			else
				v4 = 10;
		}
		else
		{
			v4 = 16;
		}
	}
	if (v4 >= 2 && v4 <= 36)
	{
		if (v4 == 16 && *i == '0')
		{
			v8 = i[1];
			if (v8 == 'x' || v8 == 'X')
				i += 2;
		}
		v12 = i;
		v9 = 0;
		v13 = 0;
		while (1)
		{
			v10 = CharToDigit_99FF5(*i);
			if (v10 >= v4)
				break;
			v11 = v9;
			v9 = v10 + v4 * v9;
			if (v9 < v11)
				v13 = 1;
			++i;
		}
		if (i == v12)
			i = a1;
		if (a2)
			*a2 = i;
		if (a4 == 1 && v9 >= 0x80000000 && (v9 != 0x80000000 || v14 != 45))
			v13 = 1;
		if (v13)
		{
			//_set_errno(14);
			if (a4)
			{
				if (v14 == 45)
					result = 2147483648;
				else
					result = 0x7FFFFFFF;
			}
			else
			{
				result = -1;
			}
		}
		else
		{
			if (v14 == 45)
				v9 = 0 - v9;
			result = v9;
		}
	}
	else
	{
		//_set_errno(13);
		result = 0;
	}
	return result;
}
// 9D195: using guessed type x_DWORD _set_errno(x_DWORD);

//----- (00099FF5) --------------------------------------------------------
int CharToDigit_99FF5(unsigned __int8 a1)//27aff5 // some for VR?
{
	unsigned __int8 v2; // al

	if (a1 >= '0' && a1 <= '9')
		return a1 - '0';
	v2 = x_tolower(a1);
	if (v2 >= 'a' && v2 <= 'i')
		return v2 - 'a' + 10;
	if (v2 >= 'j' && v2 <= 'r' || v2 >= 's' && v2 <= 'z')
		return v2 - 'a' + 10;
	return '%';
}

//----- (0009A230) --------------------------------------------------------
void SetSoundFreq_9A230(int freq)//27B230
{
	switch (freq) {
		case 800:
		case 811:
		case 822:
		case 1611:
		case 1622:
		case 1644:
			soundFreqType2_E37B4 = freq;
			break;
		default:
			soundFreqType2_E37B4 = 0;
	};
}

void WriteWaveToFile(wav_t* wav, const char* name)
{
	if (wav != nullptr && wav->data_44 != nullptr)
	{
		std::string path = GetSubDirectoryPath("BufferOut");
		if (myaccess(path.c_str(), 0) < 0)
		{
			std::string exepath = get_exe_path();
			mymkdir((exepath + "/" + std::string("BufferOut")).c_str());
		}

		if (_stricmp(name, "") == 0)
		{
			name = "UNKNOWN.WAV";
		}

		path = GetSubDirectoryFilePath("BufferOut", name);
		FILE* wavFile = fopen(path.c_str(), "wb");
		fwrite((uint8_t*)wav, 1, WAVE_HEADER_SIZE_BYTES, wavFile);
		fwrite((uint8_t*)wav->data_44, 1, wav->dataSizeBytes_40, wavFile);

		fclose(wavFile);
	}
}

//----- (0006E450) --------------------------------------------------------
void PrepareEventSound_6E450(int16_t entityIndex, int16_t levelIndex, int16_t wavIndex)//24f450
{
	type_entity_0x6E8E* currentEntity;
	axis_3d* entityPos;
	unsigned int distXYZ;
	__int16 targetAngle;
	unsigned __int16 relativeYaw;
	int volCalc1;
	int volCalc2;
	int volume;
	int panSide;
	int volumePan;
	unsigned int randVal;
	__int16 playRate = 0;
	type_entity_0x6E8E* cachedEntity;
	signed int distanceXYZ;
	unsigned int distanceToPlayer;
	type_entity_0x6E8E* playerEntity;
	unsigned __int16 absoluteYaw;
	int16_t rawAngle;
	int16_t soundFlags = 0;
	axis_3d_32 positionFromPlayer;
	positionFromPlayer.x = 0;
	positionFromPlayer.y = 0;
	positionFromPlayer.z = 0;

	if (!soundActive_E3799 || !soundAble_E3798)
		return;
	currentEntity = Entities_EA3E4[entityIndex];
	cachedEntity = currentEntity;
	if (currentEntity <= Entities_EA3E4[0])
	{
		volume = 0x7FFF;
		volumePan = 0x7FFF;
	}
	else
	{
		if (currentEntity->flags_0xc_12_15.byte[0] < 0)
			return;
		entityPos = &currentEntity->position_0x4C_76;
		if (Maths::DistanceSquaredXY_584D0(
			&Entities_EA3E4[world_D41A0.players_0x2BDE[world_D41A0.LevelIndex_0xc].playerIndex_0x00a_2BE4_11240]->position_0x4C_76,
			&currentEntity->position_0x4C_76) > MaxSoundDistance)
			return;
		playerEntity = Entities_EA3E4[world_D41A0.players_0x2BDE[world_D41A0.LevelIndex_0xc].playerIndex_0x00a_2BE4_11240];
		soundFlags = cachedEntity->id_0x1A_26;
		distXYZ = Maths::DistanceXY_58490(&playerEntity->position_0x4C_76, entityPos);
		positionFromPlayer = Maths::RelativeXYZCoordinate(&currentEntity->position_0x4C_76, &playerEntity->position_0x4C_76);
		distanceToPlayer = distXYZ;
		distanceXYZ = distXYZ;
		targetAngle = Maths::GetYawAngle_581E0(&playerEntity->position_0x4C_76, entityPos);
		rawAngle = targetAngle;
		relativeYaw = Maths::AngleDifference_582B0(playerEntity->yaw_0x1C_28, targetAngle);
		absoluteYaw = relativeYaw;
		volCalc1 = 12288 * (512 - relativeYaw / 2 + 512);
		volCalc2 = (volCalc1 - (__CFSHL__(volCalc1 >> 31, 10) + (volCalc1 >> 31 << 10))) >> 10;
		volume = volCalc2 ? (0x7FFF * (volCalc2 - distanceToPlayer)) / volCalc2 : 0x7FFF;
		panSide = Maths::AngleTurnDirection_582F0(playerEntity->yaw_0x1C_28, rawAngle);
		if (volume < 512)
			return;
		if (volume > 0x7FFF)
			volume = 0x7FFF;
		if (distanceXYZ > 320)
		{
			if (absoluteYaw > 0x200u)
				absoluteYaw = 1024 - absoluteYaw;
			volumePan = (((absoluteYaw << 15) * panSide - (__CFSHL__((absoluteYaw << 15) * panSide >> 31, 9) + ((absoluteYaw << 15) * panSide >> 31 << 9))) >> 9)
				+ 0x7FFF;
			if (volumePan < 0)
				volumePan = 0;
			if (volumePan > 0xFFFF)
				volumePan = -1;
		}
		else
		{
			volumePan = 0x7FFF;
		}
		if (wavIndex >= 0x2Au)
		{
			randVal = 9377 * world_D41A0.rand_0x8 + 9439;
			if (wavIndex <= 0x2Cu)
			{
				playRate = randVal % 0x1E - 15;
			}
			else if (wavIndex == 46)
			{
				if (Entities_EA3E4[entityIndex]->actionIndex_0x45_69 == 14)
					playRate = randVal % 0x14 + 10;
				else
					playRate = randVal % 0x14 - 10;
			}
		}
	}
	switch (wavIndex)
	{
		case Caveman_7:
		case Spider_32:
		case DeepOne_38:
		case Devil_42:
		case FireFly1_43:
		case FireFly2_44:
		case Goat_46:
		case DoorC2_47:
		case Tornado_49:
		case Gloop1_50:
		case Gloop2_51:
		case Gloop3_52:
		case Gloop4_53:
		case MadDog_58:
		case MdWeller_59:
		case Zombie_62:
			soundFlags = 0;
			break;
	}
	switch (wavIndex)
	{
	case Ocean_1:
	case Crickets_2:
		if (levelIndex == world_D41A0.LevelIndex_0xc)
		{
			PlaySample_8F100(0, wavIndex, 0, 64, 0x64u, -1, IfNotPlayingPlaySample);
			UpdatePlayingSampleStatus_8F710(0, wavIndex, 70, 2u, 0);
		}
		break;
	case Explode3_3:
	case GainMana_4:
	case Ally_6:
	case FireBall_9:
	case Quake_10:
	case FoolMana_11:
	case FireBall2_15:
	case GetSpell_18:
	case SpeedUp_19:
	case Null_20:
	case PortMake_21:
	case PortUse_22:
	case Lighting_23:
	case Explode3_24:
	case Heal_25:
	case Clang_26:
	case Splash2_27:
	case Rebound_28:
	case MeteorEx_30:
	case DeepOne_38:
	case ManaShot_40:
	case Switch_41:
	case MWorm3_48:
	case Gloop1_50:
	case Gloop2_51:
	case Gloop3_52:
	case Gloop4_53:
	case Morph_60:
	case Success2_61:
	case SpellUp_63:
	case GWell_64:
		if (ShouldUpdateSound_6EA90(volume, EntitySounds_F4FE0[wavIndex].volume_2))
		{
			EntitySounds_F4FE0[wavIndex].volume_2 = volume;
			EntitySounds_F4FE0[wavIndex].volumePan_1 = volumePan;
			EntitySounds_F4FE0[wavIndex].playRate_5 = playRate;
			EntitySounds_F4FE0[wavIndex].playType_0 = 1;
			EntitySounds_F4FE0[wavIndex].flags_3 = soundFlags;
			EntitySounds_F4FE0[wavIndex].positionFromPlayer = positionFromPlayer;
		}
		break;
	case Fire_5:
		if (levelIndex == world_D41A0.LevelIndex_0xc)
		{
			PlaySample_8F100(0, wavIndex, 0, 64, 0x64u, -1, IfNotPlayingPlaySample);
			UpdatePlayingSampleStatus_8F710(0, wavIndex, 120, 2u, 0);
		}
		break;
	case Caveman_7:
	case DragonRoar_8:
	case Bee1_12:
	case Null_13:
	case Die_16:
	case Hydra_17:
	case Spider_32:
	case Arrow1_33:
	case Arrow2_34:
	case Cymerian_37:
	case Wyvern_39:
	case Devil_42:
	case FireFly1_43:
	case FireFly2_44:
	case Goat_46:
	case MadDog_58:
	case MdWeller_59:
	case Zombie_62:
		if (ShouldUpdateSound_6EA90(volume, EntitySounds_F4FE0[wavIndex].volume_2))
		{
			EntitySounds_F4FE0[wavIndex].volume_2 = volume;
			EntitySounds_F4FE0[wavIndex].volumePan_1 = volumePan;
			EntitySounds_F4FE0[wavIndex].playRate_5 = playRate;
			EntitySounds_F4FE0[wavIndex].playType_0 = 3;
			EntitySounds_F4FE0[wavIndex].flags_3 = soundFlags;
			EntitySounds_F4FE0[wavIndex].positionFromPlayer = positionFromPlayer;
		}
		break;
	case Select_14:
	case CantUse_29:
		if (ShouldUpdateSound_6EA90(volume, EntitySounds_F4FE0[wavIndex].volume_2))
		{
			if (levelIndex == world_D41A0.LevelIndex_0xc)
			{
				EntitySounds_F4FE0[wavIndex].volume_2 = volume;
				EntitySounds_F4FE0[wavIndex].volumePan_1 = volumePan;
				EntitySounds_F4FE0[wavIndex].playRate_5 = playRate;
				EntitySounds_F4FE0[wavIndex].flags_3 = 0;
				EntitySounds_F4FE0[wavIndex].playType_0 = 1;
				EntitySounds_F4FE0[wavIndex].positionFromPlayer = positionFromPlayer;
			}
			else if (levelIndex == -1)
			{
				EntitySounds_F4FE0[wavIndex].volume_2 = volume;
				EntitySounds_F4FE0[wavIndex].volumePan_1 = volumePan;
				EntitySounds_F4FE0[wavIndex].playRate_5 = playRate;
				EntitySounds_F4FE0[wavIndex].flags_3 = soundFlags;
				EntitySounds_F4FE0[wavIndex].playType_0 = 1;
				EntitySounds_F4FE0[wavIndex].positionFromPlayer = positionFromPlayer;
			}
		}
		break;
	case Market_31:
		if (levelIndex == world_D41A0.LevelIndex_0xc)
		{
			PlaySample_8F100(0, wavIndex, 0, 64, 0x64u, -1, IfNotPlayingPlaySample);
			UpdatePlayingSampleStatus_8F710(0, wavIndex, 85, 2u, 0);
		}
		break;
	case DoorC2_47:
	case Tornado_49:
		if (ShouldUpdateSound_6EA90(volume, EntitySounds_F4FE0[wavIndex].volume_2))
		{
			EntitySounds_F4FE0[wavIndex].volume_2 = volume;
			EntitySounds_F4FE0[wavIndex].volumePan_1 = volumePan;
			EntitySounds_F4FE0[wavIndex].playRate_5 = playRate;
			EntitySounds_F4FE0[wavIndex].flags_3 = soundFlags;
			EntitySounds_F4FE0[wavIndex].playType_0 = 4;
			EntitySounds_F4FE0[wavIndex].positionFromPlayer = positionFromPlayer;
		}
		break;
	case Hit1_54:
	case Hit2_55:
	case Hit3_56:
	case Hit4_57:
		if (ShouldUpdateSound_6EA90(volume, EntitySounds_F4FE0[wavIndex].volume_2))
		{
			if (levelIndex == world_D41A0.LevelIndex_0xc)
			{
				EntitySounds_F4FE0[wavIndex].volume_2 = volume;
				EntitySounds_F4FE0[wavIndex].volumePan_1 = volumePan;
				EntitySounds_F4FE0[wavIndex].playRate_5 = playRate;
				EntitySounds_F4FE0[wavIndex].flags_3 = 0;
				EntitySounds_F4FE0[wavIndex].playType_0 = 3;
				EntitySounds_F4FE0[wavIndex].positionFromPlayer = positionFromPlayer;
			}
			else if (levelIndex == -1)
			{
				EntitySounds_F4FE0[wavIndex].volume_2 = volume;
				EntitySounds_F4FE0[wavIndex].volumePan_1 = volumePan;
				EntitySounds_F4FE0[wavIndex].playRate_5 = playRate;
				EntitySounds_F4FE0[wavIndex].flags_3 = soundFlags;
				EntitySounds_F4FE0[wavIndex].playType_0 = 3;
				EntitySounds_F4FE0[wavIndex].positionFromPlayer = positionFromPlayer;
			}
		}
		break;
	case Drip1_65:
	case Drip2_66:
	case Drip3_67:
	case Drip4_68:
	case Drip5_69:
		EntitySounds_F4FE0[wavIndex].volume_2 = volume;
		EntitySounds_F4FE0[wavIndex].volumePan_1 = volumePan;
		EntitySounds_F4FE0[wavIndex].playType_0 = 3;
		EntitySounds_F4FE0[wavIndex].playRate_5 = playRate;
		EntitySounds_F4FE0[wavIndex].flags_3 = soundFlags;
		EntitySounds_F4FE0[wavIndex].positionFromPlayer = positionFromPlayer;
		break;
	default:
		return;
	}
}

//----- (00019CA0) --------------------------------------------------------
void ChangeSoundLevel_19CA0(uint8_t option)//1faca0
{
	if (option == 1u)
	{
		if (soundAble_E3798)
		{
			gameState_D41A4.volumeKeyHeld_38591 = option;
			soundActive_E3799 = true;
		}
	}
	else if (option == 2 && musicAble_E37FC)
	{
		gameState_D41A4.volumeKeyHeld_38591 = 2;
		musicActive_E37FD = true;
		StartMusic_8E160(world_D41A0.maptypeMusic_0x235, 0x7Fu);
	}
	if (gameState_D41A4.volumeKeyHeld_38591)
	{
		world_D41A0.objectiveBoxCounter_0x36E04 = 0;
		gameState_D41A4.setting_38402 = 1;
		if (world_D41A0.players_0x2BDE[world_D41A0.LevelIndex_0xc].MenuState_0x3DF_2BE4_12221 < 6u || world_D41A0.players_0x2BDE[world_D41A0.LevelIndex_0xc].MenuState_0x3DF_2BE4_12221 > 8u)
			HandleButtonClick_191B0(20, 10);
		else
			HandleButtonClick_191B0(20, 12);
	}
}

//----- (0006EA90) --------------------------------------------------------
bool ShouldUpdateSound_6EA90(int volume1, int volume2)//24fa90
{
	return volume1 - volume2 >= -8;
}


//----- (00019D60) --------------------------------------------------------
void SetSoundEffectAndMusicLevelCoordinates_19D60(signed int volume)//1fad60
{
	int16_t height;
	int16_t width;
	int16_t posY;
	int16_t posX;

	int posYbyType = 0; // set zero, add stopper for gameState_D41A4.byte_38591 ==0
	uint8_t scale = 1;

	if (!DefaultResolutions())
	{
		scale = gameUiScale;
	}

	switch (gameState_D41A4.volumeKeyHeld_38591)
	{
	case 1:
		volume = 127;
		posYbyType = gameState_D41A4.soundVolume_6;
		break;
	case 2:
		volume = 127;
		posYbyType = gameState_D41A4.musicVolume_8;
		break;
	}
	GetPauseMenuCoordinates_2FFE0(&posX, &posY, &width, &height, scale);
	SetMousePositionInMemory_5BDC0(((int)((posYbyType * scale) * (width - (12 * scale)) / (volume * scale)) + (5 * scale)) + posX, (int)(9 * height / 2) + posY);
}

//----- (0001A070) --------------------------------------------------------
void AdjustVolume_1A070(__int16 a2)//1fb070
{
	unsigned __int8 v2; // al
	int v3; // eax
	int v4; // edx
	int v5; // esi
	int v6; // ebx
	int v7; // eax
	int v8; // ett
	int v9; // ebx
	unsigned __int8 v10; // dl
	int16_t height; // [esp+0h] [ebp-10h]
	int16_t width; // [esp+4h] [ebp-Ch]
	int16_t posY; // [esp+8h] [ebp-8h]
	int16_t posX; // [esp+Ch] [ebp-4h]
	uint8_t scale = 1;

	int a1 = 0;

	if (!DefaultResolutions())
	{
		scale = gameUiScale;
	}

	if (inputState_18058C.joystickMode_1805C2 == 7 || inputState_18058C.joystickMode_1805C2 == 1 || inputState_18058C.joystickMode_1805C2 == 2)
		SetCursor_8CD27((*filearray_2aa18c[filearrayindex_POINTERSDATTAB].posistruct)[cursorSpriteIndex_D419E]); //fixit
	GetPauseMenuCoordinates_2FFE0(&posX, &posY, &width, &height, scale);
	v2 = gameState_D41A4.volumeKeyHeld_38591;
	if (v2 >= 1u)
	{
		if (v2 <= 1u)
		{
			v3 = width;
			v4 = width;
		}
		else
		{
			if (v2 != 2)
				goto LABEL_12;
			v4 = 3 * width;
			v3 = 3 * width;
		}
		a1 = 127;
		a2 = (v3 - (__CFSHL__(v4 >> 31, 2) + 4 * (v4 >> 31))) >> 2;
	}
LABEL_12:
	if (inputState_18058C.MouseButtonState_18059C & 1 || inputState_18058C.MouseButtonState_18059C & 2 || inputState_18058C.MouseButtonState_18059C & 4 || inputState_18058C.MouseButtonState_18059C & 8 || pressedKeys_180664[47] || pressedKeys_180664[50])
	{
		v5 = width - (12 * scale);
		v6 = inputState_18058C.mouse_1805B0.x - (posX + (4 * scale));
		if (v6 < 0)
			v6 = 0;
		if (v6 > v5)
			v6 = width - (12 * scale);
		v8 = a1 * v6;
		v7 = a1 * v6 / v5;
		v9 = a1 * v6 / v5;
		if (v8 / v5 < 0)
			v9 ^= v7;
		if (v9 > 127)
			v9 = 127;
		v10 = gameState_D41A4.volumeKeyHeld_38591;
		if (v10 >= 1u)
		{
			if (v10 <= 1u)
			{
				PrepareEventSound_6E450(
					world_D41A0.players_0x2BDE[world_D41A0.LevelIndex_0xc].playerIndex_0x00a_2BE4_11240,
					world_D41A0.LevelIndex_0xc,
					8);
				PlayEntitySounds_6E150();
				if (gameState_D41A4.soundVolume_6 != v9)
				{
					gameState_D41A4.soundVolume_6 = v9;
					SetSoundVolume_8E470((signed __int16)v9);
				}
			}
			else if (v10 == 2 && gameState_D41A4.musicVolume_8 != v9)
			{
				gameState_D41A4.musicVolume_8 = v9;
				SetMusicVolume_8E410(v9);
			}
		}
		ClearMouseButtonState_19A50();
	}
	else
	{
		gameState_D41A4.volumeKeyHeld_38591 = pressedKeys_180664[47];
		HandleButtonClick_191B0(20, gameState_D41A4.savedMenuState_38544);
		SetCursor_8CD27((*filearray_2aa18c[filearrayindex_POINTERSDATTAB].posistruct)[0]); //Set cursor to Null (Don't Draw)
		SetMousePositionInMemory_5BDC0(posX + a2, posY + 5 * height / 2);
		if (gameState_D41A4.OptionsSettingFlag_24 & GAME_PAUSED)
		{
			EndSample_8D8F0();
			StopMusic_8E020();
		}
	}
}

//----- (00046DD0) --------------------------------------------------------
void InitSoundAndMusic_46DD0()//227DD0
{
	//char* v3; // eax
	//int v4; // edx
	//char v5; // bl
	//char v6; // dl
	//char v8[512]; // [esp+0h] [ebp-40h]
	// fix if begin
	//v4 = 0;
	// end

	SetAllocationTag_83CC0(20);
	if (!soundInitialized_D4B50)
	{
		soundInitialized_D4B50 = 1;
		if (((gameState_D41A4.setting_byte1_22) & 0x40) || PackedGameData())//fix it; tests without the game: no sound data
		{
			PrintTextMessage_70910((char*)"Sound Disabled\0");
			musicActive_E37FD = false;
			soundActive_E3799 = false;
			musicAble_E37FC = false;
			soundAble_E3798 = false;
		}
		else
		{
			sprintf(printbuffer, "%s/%s", gameDataPath.c_str(), "sound");
			PrintTextMessage_70910((char*)"Initialise Sound\0");
			InitSoundAndMusic_90FD0(/*v3*//*v3, v4, a3*/); //fix it sound off here!
			if (!soundActiveL_E2A14)
				myprintf("ERROR: NOT ENOUGH MEMORY FOR SOUNDS\n");
			if ((gameState_D41A4.setting_byte4_25) & 0x40)//fix it
				InitMusicBank_8EAD0(1);
		}
		if (soundAble_E3798 || musicAble_E37FC)
		{
			TimerIdx_F42A4 = AilRegisterTimer_92600(SimpleTimer_46820);
			AilSetTimerFrequency_92930(TimerIdx_F42A4, 120);
			AilStartTimer_92BA0(TimerIdx_F42A4);
			soundTimerInstalled_D4B51 = 1;
		}
		else
		{
			SetProgrammableIntervalTimer_6FDA0();
		}
		//v5 = x_BYTE_E3798_sound_active2;
		if (!soundAble_E3798 && !musicAble_E37FC && cdSpeechEnabled_E2A28)
		{
			StopCdPlayback_86860(cdDrive_1803EC);
			CloseCdDriver_85F00();
			//v6 = gameState_D41A4.OptionsSettingFlag_24 & 0xBF;
			cdSpeechEnabled_E2A28 = soundAble_E3798;
			(gameState_D41A4.OptionsSettingFlag_24) &= SPEECH_DISABLED;
		}
	}
	SetAllocationTag_83CC0(21);
}

//----- (00046F50) --------------------------------------------------------
void ReleaseSoundTimer_46F50()//227f50
{
	if (soundTimerInstalled_D4B51)
		AilReleaseTimer_92DC0(TimerIdx_F42A4);
	else
		ClearProgrammableIntervalTimer_6FE20();
	EndAllSound_986E0();
}

//----- (00059A50) --------------------------------------------------------
uint32_t FadeDownSoundVolume_59A50()//23aa50
{
	int result; // eax

	if (IsVolumeFaded_D4B7A == 1)
	{
		AilReleaseTimer_92DC0(TimerIdx_F4940);
		IsVolumeFaded_D4B7A = 0;
	}
	SetSoundVolume_8E470(gameState_D41A4.soundVolume_6 / 3);
	FadeVolume_D4B78 = gameState_D41A4.soundVolume_6 / 3;
	SetMusicVolume_8E410((gameState_D41A4.musicVolume_8 / 3));
	result = gameState_D41A4.musicVolume_8 / 3;
	fadeMusicVolume_D4B79 = gameState_D41A4.musicVolume_8 / 3;
	gameState_D41A4.setting_38545 |= 0x40u;
	return result;
}

//----- (00059AF0) --------------------------------------------------------
void StopCdPlayBackAndFadeUp_59AF0()//23aaf0
{
	//int result; // eax

	StopCdPlayback_86860(cdDrive_1803EC);
	TimerIdx_F4940 = AilRegisterTimer_92600(FadeUpSoundVolume_59B50);
	AilSetTimerFrequency_92930(TimerIdx_F4940, 120);
	AilStartTimer_92BA0(TimerIdx_F4940);
	IsVolumeFaded_D4B7A = 1;
	//result = (int)x_D41A0_BYTEARRAY_4;
	gameState_D41A4.setting_38545 &= 0xBFu;
	//return result;
}

//----- (00059B50) --------------------------------------------------------
uint32_t FadeUpSoundVolume_59B50(uint32_t interval)
{
	__int16 v0; // bx
	__int16 v1; // dx

	v0 = gameState_D41A4.soundVolume_6;
	if ((unsigned __int8)FadeVolume_D4B78 != v0
		|| (HIBYTE(v1) = HIBYTE(v0), LOBYTE(v1) = fadeMusicVolume_D4B79, v1 != gameState_D41A4.musicVolume_8))
	{
		if ((signed __int16)(unsigned __int8)FadeVolume_D4B78 < gameState_D41A4.soundVolume_6)
			SetSoundVolume_8E470((unsigned __int8)++FadeVolume_D4B78);
		if ((signed __int16)(unsigned __int8)fadeMusicVolume_D4B79 < gameState_D41A4.musicVolume_8)
			SetMusicVolume_8E410(++fadeMusicVolume_D4B79);
	}
	else
	{
		IsVolumeFaded_D4B7A = 0;
		AilReleaseTimer_92DC0(TimerIdx_F4940);
	}
	return interval;
}

//----- (00059BF0) --------------------------------------------------------
void RestoreSoundVolume_59BF0()//23abf0
{
	if (IsVolumeFaded_D4B7A == 1)
	{
		AilReleaseTimer_92DC0(TimerIdx_F4940);
		IsVolumeFaded_D4B7A = 0;
	}
	SetSoundVolume_8E470(gameState_D41A4.soundVolume_6);
	SetMusicVolume_8E410(gameState_D41A4.musicVolume_8);
}

//----- (0006E150) --------------------------------------------------------
void PlayEntitySounds_6E150()//24f150
{
	auto playerEntity = Entities_EA3E4[world_D41A0.players_0x2BDE[world_D41A0.LevelIndex_0xc].playerIndex_0x00a_2BE4_11240];

	if (soundActive_E3799 && soundAble_E3798 && (!(gameState_D41A4.OptionsSettingFlag_24 & GAME_PAUSED) || gameState_D41A4.volumeKeyHeld_38591))
	{
		for (int i = 0; i < 70; i++)
		{
			switch (EntitySounds_F4FE0[i].playType_0)
			{
			case 1:
				RestartOrIfNotExistingPlaySample_75110(EntitySounds_F4FE0[i].flags_3, i, EntitySounds_F4FE0[i].volume_2, EntitySounds_F4FE0[i].volumePan_1, EntitySounds_F4FE0[i].playRate_5);
				SetSamplePositionFromPlayer(EntitySounds_F4FE0[i].flags_3, i, EntitySounds_F4FE0[i].positionFromPlayer);
				EntitySounds_F4FE0[i].playType_0 = 0;
				EntitySounds_F4FE0[i].word_4 = 2;
				break;
			case 2:
				AlwaysPlaySample_751B0(EntitySounds_F4FE0[i].flags_3, i, EntitySounds_F4FE0[i].volume_2, EntitySounds_F4FE0[i].volumePan_1, EntitySounds_F4FE0[i].playRate_5);
				SetSamplePositionFromPlayer(EntitySounds_F4FE0[i].flags_3, i, EntitySounds_F4FE0[i].positionFromPlayer);
				EntitySounds_F4FE0[i].playType_0 = 0;
				EntitySounds_F4FE0[i].word_4 = 2;
				break;
			case 3:
				IfNotPlayingPlaySample_75160(EntitySounds_F4FE0[i].flags_3, i, EntitySounds_F4FE0[i].volume_2, EntitySounds_F4FE0[i].volumePan_1, EntitySounds_F4FE0[i].playRate_5);
				SetSamplePositionFromPlayer(EntitySounds_F4FE0[i].flags_3, i, EntitySounds_F4FE0[i].positionFromPlayer);
				EntitySounds_F4FE0[i].playType_0 = 0;
				EntitySounds_F4FE0[i].word_4 = 2;
				break;
			case 4:
				if (EntitySounds_F4FE0[i].volume_2 == 512)
					AilEndSamplePlayingByIndex_8F420(0, i);
				else
					PlaySample_8F100(0, i, (signed int)EntitySounds_F4FE0[i].volume_2 >> 8, 64, 0x64u, 0, IfNotPlayingPlaySample);
				EntitySounds_F4FE0[i].playRate_5 = 2;
				EntitySounds_F4FE0[i].playType_0 = 0;
				break;
			default:
				break;
			}
			EntitySounds_F4FE0[i].volume_2 = 0;
		}
	}
}

//----- (00072CB0) --------------------------------------------------------
/*int sub_72CB0(unsigned __int8* a1, int a2)
{
	int v3; // [esp+4h] [ebp-Ch]
	int v4; // [esp+8h] [ebp-8h]
		v3 += *v5++;
	}
	return v3;
}*/

//----- (00075110) --------------------------------------------------------
void RestartOrIfNotExistingPlaySample_75110(int16_t flags, int16_t wavIndex, int16_t volume, uint16_t volumePan, int16_t playRate)
{
	PlaySample_8F100(flags, wavIndex, volume >> 8, 127 * volumePan / 0xFFFF, playRate + 100, 0, RestartOrIfNotExistingPlaySample);
}

//----- (00075160) --------------------------------------------------------
void IfNotPlayingPlaySample_75160(int16_t flags, int16_t wavIndex, int16_t volume, uint16_t volumePan, int16_t playRate)
{
	PlaySample_8F100(flags, wavIndex, volume >> 8, 127 * volumePan / 0xFFFF, playRate + 100, 0, IfNotPlayingPlaySample);
}

//----- (000751B0) --------------------------------------------------------
void AlwaysPlaySample_751B0(int16_t flags, int16_t wavIndex, int16_t volume, uint16_t volumePan, int16_t playRate)
{
	PlaySample_8F100(flags, wavIndex, volume >> 8, 127 * volumePan / 0xFFFF, playRate + 100, 0, AlwaysPlaySample);
}

//----- (00085F60) --------------------------------------------------------
int MsfToFrames_85F60(int a1)//266f60
{
	return 75 * BYTE1(a1) + 4500 * BYTE2(a1) + (unsigned __int8)a1;
}

/*
//----- (00085FD0) --------------------------------------------------------
bool AllocCdBuffers_85FD0()//266fd0
{
	//int v0; // ax
	// 2B3A6C - D5020000A11A0000
	//cdDriveReady_E2A6C
	cdDriveReady_E2A6C = (int)AllocMemory_85EB0(0x2);
	x_DWORD_E2A70 = (int)AllocMemory_85EB0(0x100);
	return cdDriveReady_E2A6C && x_DWORD_E2A70;
}
// E2A6C: using guessed type int cdDriveReady_E2A6C;
// E2A70: using guessed type int x_DWORD_E2A70;
*/

//----- (00086A00) --------------------------------------------------------
void InitialiseCdAudio_86A00()//267a00
{
	//int result; // eax
	int v1; // ebx
	int v2x; // ebx
	unsigned __int16 v2; // bx
	int v3; // esi
	int v4; // ST04_4
	signed __int16 v5; // bx
	unsigned __int16 i; // ax
	int v7; // edi
	unsigned __int16 v8; // bx
	int v9; // eax
	unsigned __int16 v10; // bx
	int v11; // esi
	int v12; // eax
	unsigned __int16 v13; // ax
	int v14; // edx
	int v15; // ecx

	//v0 = malloc(1000 * sizeof(uint8_t));/

	if (CheckReadyCdDriveIsReady_85FD0())
	{
		if (QueryInstalledCdDrives_86010())
		{
			if (!CheckCdDrive_86550())
			{
				CloseCdDriver_85F00();
				return;
			}

			v1 = 0;
			while (1)
			{
				v2x = QueryCdTracks_86270((uint16_t)cdDrive_1803EC);
				if ((v2x & 0x8000) == 0)
					break;
				j___delay(1000);
				if ((_WORD)++v1 == 4)
					CloseCdDriver_85F00();
			}
			TrackStartIdx_1804A1 = MinTrackIdx_180471;
			v2 = (uint8_t)MinTrackIdx_180471;
			TrackEndIdx_18049E = MaxTrackIdx_180472;
			while (v2 <= (signed int)(uint8_t)MaxTrackIdx_180472)
			{
				QueryCdTrack_86370(cdDrive_1803EC, v2);
				v3 = v2;
				v4 = cdTrackInfo_180486;
				cdTrackAudio_1803EE[v2++] = (cdTrackFlags_18048A & 0x40) == 0;
				TrackOffsets_180084[v3] = MsfToFrames_85F60(v4);
			}
			v5 = 0;
			for (i = (uint8_t)MinTrackIdx_180471; i <= (signed int)(uint8_t)MaxTrackIdx_180472; i++)
			{
				if (cdTrackAudio_1803EE[i])
					v5 = 1;
			}
			if (v5)
			{
				v7 = TrackOffsets_180084[1];
				v8 = (uint8_t)MinTrackIdx_180471;
				while (1)
				{
					v9 = v8;
					if (v8 > (signed int)(uint8_t)MaxTrackIdx_180472)
						break;
					++v8;
					TrackOffsets_180084[v9] -= v7;
				}
				v10 = (uint8_t)MinTrackIdx_180471;
				while (v10 <= (signed int)(uint8_t)MaxTrackIdx_180472)
				{
					v11 = v10;
					if (v10 == (uint8_t)MaxTrackIdx_180472)
						v12 = MsfToFrames_85F60(cdLeadOut_180473) - v7;
					else
						v12 = TrackOffsets_180084[1 + v11];
					cdTrackStarts_180214[v11] = v12;
					v13 = v10;
					v14 = TrackOffsets_180084[v10];
					v15 = cdTrackStarts_180214[v10++];
					cdTrackStarts_180214[v13] = v15 - v14;
				}
				InitCdAudioRequest_86460(cdDrive_1803EC);
				cdSpeechEnabled_E2A28 = 1;
			}
			else
			{
				CloseCdDriver_85F00();
			}
		}
		else
		{
			CloseCdDriver_85F00();
		}
	}
}

//----- (00086EB0) --------------------------------------------------------
void PlayCDTrackSegmentNumber_86EB0(uint8_t trackIdx, uint8_t segmentIdx, bool paletteFlash)//267eb0
{
	//int v3; // eax
	uint8_t trackId_v4; // dl
	//int v5; // eax
	int32_t startPos_v6; // bx
	int32_t length_v7; // ax

	//v3 = 42 * a1;
	//v4 = x_BYTE_DB080[v3];
	trackId_v4 = CdTracks_DB080[trackIdx].TrackIdx_0;
	/*v5 = 4 * a2 + v3;
	v6 = *(__int16*)((char*)&x_BYTE_DB080[2] + v5);
	v7 = *(__int16*)((char*)&x_BYTE_DB080[4] + v5);*/
	startPos_v6 = CdTracks_DB080[trackIdx].TrackSegments_DB080[segmentIdx].startPos_0 * 13.33333333333;
	length_v7 = CdTracks_DB080[trackIdx].TrackSegments_DB080[segmentIdx].length_2 * 13.33333333333;
	if (trackId_v4 && length_v7)
	{
		if (paletteFlash)
			PlayCDTrackSegmentWithPaletteFlash_86F70(trackId_v4, startPos_v6, length_v7);
		else
			PlayCDTrackSegment_86FF0(trackId_v4, startPos_v6, length_v7);
	}
}
// DB082: using guessed type __int16 x_WORD_DB082[];
// DB084: using guessed type __int16 x_WORD_DB084[];

void PlayCDTrackSegmentForSecretLevel_86F20(char a1)//267f20
{
	int trackIdx; // eax
	unsigned __int8 trackIdx_v2; // dl
	int32_t startPos_v3; // bx
	int32_t length_v4; // ax

	//v1 = 21 * ((a1 != 0) + 25);
	//v2 = x_BYTE_DB080[v1 * 2];
	/*v3 = *(int16_t*)&x_BYTE_DB080[2 + v1 * 2];
	v4 = *(int16_t*)&x_BYTE_DB080[4 + v1 * 2];*/
	trackIdx = ((a1 != 0) + 25);
	trackIdx_v2 = CdTracks_DB080[trackIdx].TrackIdx_0;
	startPos_v3 = CdTracks_DB080[trackIdx].TrackSegments_DB080[0].startPos_0;
	length_v4 = CdTracks_DB080[trackIdx].TrackSegments_DB080[0].length_2;
	if (trackIdx_v2)
	{
		if (length_v4)
			PlayCDTrackSegmentWithPaletteFlash_86F70(trackIdx_v2, startPos_v3, length_v4);
	}
}
// DB082: using guessed type __int16 x_WORD_DB082[];
// DB084: using guessed type __int16 x_WORD_DB084[];

//----- (00086F70) --------------------------------------------------------
void PlayCDTrackSegmentWithPaletteFlash_86F70(uint8_t trackIdx, int32_t startPosMs, int32_t lengthMs)//267f70
{
	if (cdSpeechEnabled_E2A28 && (musicAble_E37FC || soundAble_E3798))
	{
		TimerIdx_180078 = AilRegisterTimer_92600(FadePalettes_86EA0);
		AilSetTimerFrequency_92930(TimerIdx_180078, 50);
		AilStartTimer_92BA0(TimerIdx_180078);
		PlayCDTrackSegment_86FF0(trackIdx, startPosMs, lengthMs);
		AilReleaseTimer_92DC0(TimerIdx_180078);
	}
}
// E2A28: using guessed type char x_BYTE_E2A28;
// E3798: using guessed type char x_BYTE_E3798_sound_active2;
// E37FC: using guessed type char x_BYTE_E37FC;
// 180078: using guessed type int x_DWORD_180078;

//----- (00086FF0) --------------------------------------------------------
void PlayCDTrackSegment_86FF0(uint8_t trackIdx, int32_t startPosSec, int32_t lengthMs)//267ff0
{
	if (cdSpeechEnabled_E2A28 && (musicAble_E37FC || soundAble_E3798))
	{
		PlayingTrackIdx_1803E8 = trackIdx;
		StopCdPlayback_86860(cdDrive_1803EC);
		if ((uint16_t)PlayingTrackIdx_1803E8 >= TrackStartIdx_1804A1
			&& (uint16_t)PlayingTrackIdx_1803E8 <= TrackEndIdx_18049E)
		{
			if (cdTrackAudio_1803EE[(uint16_t)PlayingTrackIdx_1803E8])
			{
				PlayCdAudio_86780(cdDrive_1803EC, TrackOffsets_180084[(uint16_t)PlayingTrackIdx_1803E8] + startPosSec, lengthMs);
				PlayCdTrackSegment(trackIdx, startPosSec, lengthMs);
			}
		}
	}
}
// E2A28: using guessed type char x_BYTE_E2A28;
// E3798: using guessed type char x_BYTE_E3798_sound_active2;
// E37FC: using guessed type char x_BYTE_E37FC;
// 180084: using guessed type int TrackOffsets_180084[];
// 1803E8: using guessed type __int16 PlayingTrackIdx_1803E8;
// 1803EA: using guessed type __int16 x_WORD_1803EA;
// 1803EC: using guessed type __int16 cdDrive_1803EC;

//----- (00092160) --------------------------------------------------------
int AilBackground_92160()
{
	return AilApiBackground_A16A2();
}
