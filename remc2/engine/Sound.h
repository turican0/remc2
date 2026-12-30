#pragma once

#include "ail_sound.h"
#include "Basic.h"
#include "WavIndexes.h"
#include "../utilities/Wave.h"
#include "../engine/CommandLineParser.h"
#include "../portability/port_show_perifery.h"
#include "../portability/port_sdl_sound.h"
#include "XmiInfo.h"

#pragma pack(push, 1)
typedef struct {//lenght 12
	int16_t playType_0;
	int16_t volumePan_1;
	int16_t volume_2;
	int16_t flags_3;
	int16_t word_4;
	int16_t playRate_5;
	axis_3d_32 positionFromPlayer;
}type_F4FE0;

typedef struct {
	int32_t par1;
	int16_t par2;
} type_str_32_16; // weak
#pragma pack(pop)

extern bool soundActive_E3799;
extern bool musicActive_E37FD;
extern bool soundAble_E3798;
extern bool musicAble_E37FC;
extern int soundEventDelay_E3844;
extern int fileReadBuffer_E387C;
extern FILE* soundEventFile_E3840;
extern __int16 m_iNumberOfTracks;
extern int fileReadBuffer_E387C;
extern int8_t soundActiveL_E2A14;
extern int8_t soundActiveH_E2A14;
extern __int16 SoundNumber_E37B6;
extern bool autoScanForSoundHardware_E379B;
extern __int16 x_WORD_E3828;
extern int x_DWORD_E3824;
extern __int16 x_WORD_E381C;
extern __int16 x_WORD_E381E;
extern __int16 x_WORD_E3820;
extern __int16 x_WORD_E3822;
extern __int16 x_WORD_E387A;
extern __int16 x_WORD_E387A;
extern int x_DWORD_E383C;
extern __int16 x_WORD_E3834;
extern type_E3808_music_header* musicHeader_E3808;
extern char musicDriverType_180C84;
extern int16_t CurrentPaletteFade_181B44;
extern char cdSpeechEnabled_E2A28; // weak
extern type_F4FE0 EntitySounds_F4FE0[70];

extern uint8_t* trackerFilterA_182188[];
extern uint8_t* trackerFilterB_1821A0[];
extern uint8_t* trackerFilterC_1821B8[];
extern uint8_t* trackerFilterD_1821D0[];
extern uint8_t* trackerFilterE_1821E8[];

extern int x_DWORD_17FF10; // weak
extern int cdDriveReady_E2A6C;

const uint32_t AilSampleLoaded = 1;
const uint32_t AilSampleStopped = 2;
const uint32_t AilSampleStarted = 4;

const uint8_t AlwaysPlaySample = 1;
const uint8_t IfNotPlayingPlaySample = 2;
const uint8_t RestartOrIfNotExistingPlaySample = 3;
const uint32_t MaxSoundDistance = 0x9000000;

extern type_E37A0_sound_buffer2* soundIndex_E37A0;

void InitSound_8D290();
void LoadSoundsWithFallback_8D800();
void EndSample_8D8F0();
void ForgetSounds(); // the next 265300 reads the bank again
void InitMusic_8D970();
void StopMusic_8E020();
int MusicTriggerCallback_8E0D0(HSEQUENCE hSequence, int a2, int a3);
void StartMusic_8E160(int track, int volume, bool animation = false);
void SetMusicVolume_8E410(int master_volume);
void SetSoundVolume_8E470(int volume);
bool InitMusicBank_8EAD0(int channel);
void GetMusicSequenceCount();
bool LoadMusicTrack(FILE* filehandle, uint8_t drivernumber);
int ReadIntoFileBuffer_8F0AB(FILE* a1, int a3);
void PlaySample_8F100(uint32_t a1, int16_t wavIndex, int volume, int volumePan, uint16_t playRate, int8_t loopCount, uint8_t playType);
void SetSamplePositionFromPlayer(uint32_t flags, int16_t wavIndex, axis_3d_32 entityPosition);
void AilEndSamplePlayingByIndex_8F420(int flags, __int16 wavIndex);
bool IsSamplePlaying(int flags, int16_t wavIndex);
void UpdatePlayingSampleStatus_8F710(int flags, __int16 wavIndex, int targetVolume, unsigned __int8 timerDurationMultiplier, char volScale);
int32_t StopTimer_8F850(uint32_t interval);
void InitSoundAndMusic_90FD0();
void InitAWE32orMPU401_91010();
void RestoreMixerSettings_91420();
bool DebugSoundTimer_916F0();
void AilShutdown_919C0();
void AilSetPreference_91A80(uint32_t number, int32_t value);
void AilLock_91BD0();
void AilUnlock_91BF0();
uint16_t AilApiGetRealVect_A121D(uint32_t vectnum);
void AilSetRealVect_91D50(uint32_t vectnum, uint16_t real_ptr);
void AilRestoreUSE16ISR_91E90(int32_t isr);
void EndSounds_99C10();
void EndMusic_99C90();
HDIGDRIVER AilInstallDigDriverFile_93330(char* filename, IO_PARMS* IO);

int InitializeCdDriver_85E40();
int QueryInstalledCdDrives_86010();
void CloseCdDriver_85F00();
bool CheckReadyCdDriveIsReady_85FD0();
int16_t SendCdDriveCommand_85EB0(int16_t command);
bool StopCdPlayback_86860(uint16_t a1);
int16_t QueryCdTracks_86270(uint16_t a1);
int CheckCdDrive_86550();
char QueryCdAudioStatus_86930(uint16_t a1);
char PlayCdAudio_86780(uint16_t a1, int  /*a2*/, int  /*a3*/);
void InitCdAudioRequest_86460(uint16_t a1);
int16_t GetCdTrackStatus_86180(uint16_t a1);
int16_t QueryCdTrack_86370(uint16_t a1, char  /*a2*/);

int AilInstallDigIni_931F0(HDIGDRIVER* a2, char* digPath);
HMDIDRIVER AilInstakkMidiDriverFile_95850(char* filename, IO_PARMS* IO);
int32_t AilInstallMidiIni_95710(HMDIDRIVER* mdi, char* fileName);
void AilDelay_920D0(int a1);
int AilBackground_92160();
bool AilReadIniFile_92190(AIL_INI* INI, char* filename);
IO_PARMS* AilGetIoEnvironment_92ED0(AIL_DRIVER* drvr);
AIL_DRIVER* AilInstallDriver_93010(uint8_t* driver_image, int32_t n_bytes);//274010
int AilUninstallDriver_93160(AIL_DRIVER* ailDriver);
int AilUninstallDigDriver_93480(HDIGDRIVER hDigDriver);
HSAMPLE AilAllocateSampleHandle_93510(HDIGDRIVER hDigDriver);
void AilInitSample_93830(HSAMPLE sample);
int32_t AilSetSampleFile_938C0(HSAMPLE S, uint8_t* pWaveData, int32_t block);
void AilSetSampleAddress_93A10(HSAMPLE S, uint8_t* start, uint32_t len);
void AilStartSample_93B50(HSAMPLE S);

int AilRegisterTimer_92600(uint32_t(*callback)(uint32_t));
int RegisterTimer_A16AE(uint32_t(*callback)(uint32_t));
void AilSetTimerFrequency_92930(int timerIdx, unsigned long hertz);
void AilSetTimerPeriod_A1840(int timerIdx, unsigned long hertz);
void AilSetTimerPeriod_92890(int timerIdx, unsigned long microseconds);
void SetTimerPeriod_A1810(int timerIdx, unsigned long microseconds);
void AilStartTimer_92BA0(int timerIdx);
void StartTimer_A1768(int timerIdx);
void AilReleaseTimer_92DC0(int timerIdx);
void ReleaseTimer_A171D(int timerIdx);
uint32_t FadeSamples_8F4B0(uint32_t interval);
uint32_t SimpleTimer_46820(uint32_t interval);

void AilEndSample_93D00(HSAMPLE S);
void AilSetSamplePlaybackRate_93D90(HSAMPLE S, int32_t playback_rate);
void AilSetSampleVolume_93E30(HSAMPLE S, int32_t volume);
void AilSetSampleVolumePan_93ED0(HSAMPLE S, int32_t volume);
void AilSetSampleLoopCount_93F70(HSAMPLE S, int loop_count);
uint32_t AilSampleStatus_94010(HSAMPLE S);
void AilDigitalMasterVolume_94650(int master_volume);
EOS_callback_type AilRegisterEosCallback_95140(HSAMPLE sample, EOS_callback_type a2);
void AilSetSampleUserData_953E0(HSAMPLE S, int a2, int a3);
int AilSampleUserData_95480(HSAMPLE S, int a2);
int AilUninstallMidiDriver_959A0(HMDIDRIVER  mdi);
HSEQUENCE AilAllocateSequenceHandle_95A30(HMDIDRIVER mdi);
int32_t AilInitSequence_95C00(HSEQUENCE hSequence, uint8_t* start, int32_t sequence_num, uint32_t track);
void AilStartSequence_95D50(HSEQUENCE hSequence, uint32_t track);
void AilStopSequence_95DE0(HSEQUENCE hSequence);
void AilResumeSequence_95E70(HSEQUENCE hSequence);
void AilEndSequence_95F00(HSEQUENCE hSequence);
void AilSetSequenceVolume_96030(int32_t volume, int32_t milliseconds);
int AilSequenceStatus_96170(HSEQUENCE hSequence);
void AilSetXMidiMasterVolume_96670(int32_t master_volume);
int32_t AilMdiDriverType_969A0(HMDIDRIVER mdi);
void AilSetGtlFilenamePrefix_96AE0(char* samplePath);
void AilSequencePosition_97330(HSEQUENCE hSequence, x_DWORD* a2, x_DWORD* a3);
void AilBranchIndex_97480(HSEQUENCE hSequence, int a2);
void AilRegisterTriggerCallback_97670(HSEQUENCE hSequence, xCALLBACK a2);
int AilLockChannel_97F90(MDI_DRIVER* a1);
void AilReleaseChannel_980D0(HMDIDRIVER mdi, int a2);
void AilMapSequenceChannel_98170(HSEQUENCE a1, int a2, int a3);
void AilSendChannelVoiceMessage_98360(HMDIDRIVER mdi, HSEQUENCE hSequence, int32_t status, int32_t data_1, int32_t data_2);
void EndAllSound_986E0();
void SetMusicVolume_98790(int milliseconds, int volume);
bool LoadSounds_84300(uint8_t soundBank);
void LoadSoundDataFromBuffer_844A0(uint16_t count);
bool ReadAndDecompressSound(FILE* file, uint8_t soundIndex2);
bool AilApiReadIni_9E3A0(AIL_INI* INI, char* filename);
void AilSetPreference_9E6E0(uint32_t number, int32_t value);
AIL_DRIVER* AilApiInstallDriver_9E720(uint8_t* driver_image, int32_t n_bytes);//27f720
int AilApiUninstallDriver_9EA60(AIL_DRIVER* ailDriver);
IO_PARMS* AilApiGetIoEnvironment_9EB60(AIL_DRIVER* drvr);
void SetDefaultAilPreferences_9EC30();
void UninstallDrivers_9ED70();
void AilReleaseAllTimers_92E50();
void ReleaseAllTimers_A1744();
int PlayNextSampleCallback_9EE70();
void StopMainSample_9F040();
void ResetAwe32_9FA80();
void InitAWE32_9F740(char* a1);
int Awe32GetDramSize_9F280(HMDIDRIVER hMdiDriver);
int Awe32GetBankSizes_9F2E0(HMDIDRIVER hMdiDriver, int a2, unsigned __int16 a3, unsigned __int16 a4);
__int64 Awe32LoadRequest_9F3D0(HMDIDRIVER hMdiDriver, int a2, unsigned __int16 a3, unsigned __int16 a4);
int Awe32StreamSamples_9F4F0(HMDIDRIVER hMdiDriver, int a2, unsigned __int16 a3, unsigned __int16 a4);
int Awe32SetPresets_9F5E0(HMDIDRIVER hMdiDriver, int a2, unsigned __int16 a3, unsigned __int16 a4);
int Awe32ReleaseBank_9F6D0(HMDIDRIVER hMdiDriver, __int16 a2);
void AilApiLock_A0EEC();
void AilApiUnlock_A0EF9();
char SetProgrammableIntervalTimer_A102C(int a1);
char SetTimerPeriod_A105C(unsigned int a1);
void UpdateTimerPeriod_A108F();
void InitSoundTimers_A10F4();
void ShowPeripheryDebug_A11E2();
void AilApiSetRealVect_A1249(uint32_t vectnum, uint16_t real_ptr);
void AilApiRestoreUSE16IISR_A14DB(int isr);
unsigned int GetCallerEflags_A1520();
void SetEflags_A1524(unsigned int a1);
int32_t AilApiCallDriver_A158B(AIL_DRIVER* drvr, int32_t fn, VDI_CALL* in, VDI_CALL* out);
void AilApiDelay_A1665(int a1);
int AilApiBackground_A16A2();
void DelayLoop_A1798();
void StartDigitalPlayback_A2070(HDIGDRIVER a1);
void StopDigitalPlayback_A20D0(HDIGDRIVER a1);
void InitSampleVolume_A2110(HSAMPLE S);
bool SetDigitalHardwareFormat_A2650(HDIGDRIVER digDriver);
int InitEnvs_A2C80(HDIGDRIVER a1, IO_PARMS* a2);
int sub_A2DE0();
HDIGDRIVER CreateDigDriver_A2EA0(AIL_DRIVER* a1, IO_PARMS IO);
int UninstallDigitalDriver_A37A0(HDIGDRIVER a1);
HSAMPLE AllocateSampleHandle_A3820(HDIGDRIVER dig);
void InitSample_A38E0(HSAMPLE S);
void SetSampleAddress_A3A30(HSAMPLE S, uint8_t* start, uint32_t len);
void SetSampleType_A3A70(HSAMPLE S, int32_t a2, uint32_t a3);
void SetSamplePlaybackRate_A3AF0(HSAMPLE S, int32_t playback_rate);
int32_t GetSampleVolume_A3B10(HSAMPLE S);
void SetSampleVolume_A3B40(HSAMPLE S, int32_t volume);
int32_t GetSampleVolumePan_A3B80(HSAMPLE S);
void SetSampleVolumePan_A3BB0(HSAMPLE S, int32_t volume);
void SetSampleLoopCount_A3C90(HSAMPLE S, int loop_count);
void ApiAilStartSample_A3CB0(HSAMPLE S);
void ApiAilEndSample_A3DA0(HSAMPLE S);
EOS_callback_type RegisterEosCallback_A3EB0(HSAMPLE S, EOS_callback_type EOS);
void SetSampleUserData_A3F00(HSAMPLE S, int a2, int a3);
int SampleUserData_A3F30(HSAMPLE S, int index);
void SetDigitalMasterVolume_A3F70(HDIGDRIVER driver, int a2);
void ProcessSampleBlock_A43E0(HSAMPLE sample);
int sub_A47A0();
void SubSetSampleFile_A47C0(uint8_t* pWavData, HSAMPLE S);
int sub_A4920();
bool SetSampleFile_A4B20(HSAMPLE S, uint8_t* pWavData, int32_t block);
signed int GetMidiMessageLength_A4E10(char a1);
void FlushMidiBuffer_A4EB0(HMDIDRIVER a1);
void SendMidiChannelMessage_A4F10(HMDIDRIVER a1, char a2, char a3, char a4);
void SendMidiSysExMessage_A4FD0(HMDIDRIVER a1, uint8_t* a2, unsigned int a3);
int32_t ReadMidiVariableLength_A5040(uint8_t** ptr);
unsigned int SwapEndian32_A50A0(int a1);
uint8_t* FindXmidiSequence_A50F0(uint8_t* a1, int a2);
int GetLoggedMidiControlValue_A5210(CTRL_LOG* a1, char a2, unsigned int a3);
void LogMidiControlValue_A5530(CTRL_LOG* a1, char a2, unsigned int a3, unsigned __int8 a4);
void SendSequenceMidiMessage_A5850(HSEQUENCE hSequence, char a2, unsigned int a3, signed int a4, int a5);
void StopAllSequenceNotes_A5E50(HSEQUENCE hSequence);
void StopSequenceChannelNotes_A5F30(HSEQUENCE hSequence, int a2);
void RestoreSequenceChannelState_A5FD0(HSEQUENCE a1, int a2);
void ResetSequenceState_A6370(HSEQUENCE hSequence);
void RewindSequence_A6490(HSEQUENCE hSequence);
void RestoreSequenceVolumes_A64C0(HSEQUENCE hSequence);
void AilXmidiService_A6530(HMDIDRIVER mdi);
int SetIoParameters_A6E00(HMDIDRIVER a1, IO_PARMS* a2);
void sub_A6F30(void* a);
HMDIDRIVER InitAilDriver_A6FB0(AIL_DRIVER* a1, IO_PARMS* a2);
int AilApiUninstallMdiDriver_A7970(HMDIDRIVER mdi);
int32_t AilApiMdiDriverType_A7990(HMDIDRIVER mdi);
void AilApiSetGTLFilenamePrefix_A7AA0(char* samplePath);
HSEQUENCE AilApiAllocateSequenceHandle_A7B30(HMDIDRIVER mdi);
void StopAndResetSequence_A7BF0(HSEQUENCE hSequence);
int32_t AilApiInitMusicSequence_A7C20(HSEQUENCE hSequence, void* start, int32_t sequence_num, uint32_t track);
void AilApiStartSequence_A8010(HSEQUENCE hSequence, uint32_t track);
void AilApiStartSequenceOrig_A8010(HSEQUENCE hSequence);
void AilApiStopSequence_A8050(HSEQUENCE hSequence);
void AilApiResumeSequence_A8180(HSEQUENCE hSequence);
void AilApiEndSequence_A8250(HSEQUENCE hSequence);
void AilAPISetSequenceVolume_A8360(HSEQUENCE hSequence, int32_t volume, int32_t milliseconds);
void AilApiSetXMidiMasterVolume_A84D0(HMDIDRIVER mdi, int32_t master_volume);
int AilApiSequenceStatus_A8410(HSEQUENCE hSequence);
void GetSequenceBeatPosition_A8830(HSEQUENCE hSequence, x_DWORD* a2, x_DWORD* a3);
void BranchToSequenceMarker_A8900(HSEQUENCE hSequence, int marker);
void AilApiTriggerCallback_A8A20(HSEQUENCE hSequence, xCALLBACK callback);
int AilApiLockChannel_A8BF0(MDI_DRIVER* a1);
void ReleaseMidiChannel_A8EA0(HMDIDRIVER mdi, int a2);
void MapSequenceChannel_A9080(HSEQUENCE a1, int a2, int a3);
void AilAPISendChannelVoiceMessage_A9140(HMDIDRIVER mdi, HSEQUENCE hSequence, int32_t status, int32_t data_1, int32_t data_2);
int sub_A9C00();
int sub_A9C50();
int AilApiInstallDigINI_A3720(HDIGDRIVER* dig, char* digPath);
HDIGDRIVER AilApiInstallDigDriverFile_A3600(char* filename, IO_PARMS* IO);
int32_t AilApiInstallMDIIni_A78F0(HMDIDRIVER* mdi, char* fileName);
HMDIDRIVER AilApiInstallMDIIni_A77D0(char* filename, IO_PARMS* IO);
__int16 ReadBits_98B2C(unsigned __int8 a1, int a2);
int StrToInt(const char* text, int maxDigits);
signed int AllocMem_9D4D0(int a1, uint8_t** a2, uint32_t* a3, uint32_t* a4);//27e4d0
void FreeMem_9D560(uint8_t* a1);
unsigned int SaveInterruptFlags_91F20();
signed __int64 DpmiRealMalloc_9F110(int a1);
int DpmiRealFree_9F170(int a1, unsigned __int16 a2);
int DpmiSegmentToDescriptor_9F1D0(int a1);
int DpmiLockLinearMemory_9F220(int a1);
void UpdateMusic_99970(char a1, unsigned __int8 a2);
signed int StringToLong_99E8E(char* a1, char** a2, signed int a3, int a4);
int CharToDigit_99FF5(unsigned __int8 a1);
void SetSoundFreq_9A230(int a1);
void WriteWaveToFile(wav_t* wav, const char* name);
void AIL_fix();
const char* mygetenv(const char* a1);
void PrepareEventSound_6E450(int16_t entityIdx, int16_t levelIndex, int16_t wavIndex);
void ChangeSoundLevel_19CA0(uint8_t option);
bool ShouldUpdateSound_6EA90(int a1, int a2);

extern char soundInitialized_D4B50;
extern char soundTimerInstalled_D4B51;
extern int16_t cdDrive_1803EC;
void SetSoundEffectAndMusicLevelCoordinates_19D60(signed int volume);
void AdjustVolume_1A070(__int16 a2);
void ReleaseSoundTimer_46F50();
uint32_t FadeDownSoundVolume_59A50();
void StopCdPlayBackAndFadeUp_59AF0();
uint32_t FadeUpSoundVolume_59B50(uint32_t interval);
void RestoreSoundVolume_59BF0();
void InitSoundAndMusic_46DD0();
void PlayEntitySounds_6E150();
void RestartOrIfNotExistingPlaySample_75110(int16_t flags, int16_t wavIndex, int16_t volume, uint16_t volumePan, int16_t playRate);
void IfNotPlayingPlaySample_75160(int16_t flags, int16_t wavIndex, int16_t volume, uint16_t volumePan, int16_t playRate);
void AlwaysPlaySample_751B0(int16_t flags, int16_t wavIndex, int16_t volume, uint16_t volumePan, int16_t playRate);
int MsfToFrames_85F60(int a1);
void InitialiseCdAudio_86A00();
void PlayCDTrackSegmentNumber_86EB0(uint8_t trackIdx, uint8_t segmentIdx, bool paletteFlash);
void PlayCDTrackSegmentForSecretLevel_86F20(char a1);
void PlayCDTrackSegmentWithPaletteFlash_86F70(uint8_t trackIdx, int32_t startPosMs, int32_t lengthMs);
void PlayCDTrackSegment_86FF0(uint8_t trackIdx, int32_t startPosMs, int32_t lengthMs);
__int16 DecodeHuffmanSymbol_98AE9(__int16* a1, int a2);
