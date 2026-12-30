#pragma once

#include "BasicMini.h"
#include "Spells.h"
#include "LevelStructs.h"

#ifdef _MSC_VER
#include <direct.h>  
#include <io.h>  
#include "../portability/dirent-x.h"
#else
#include "dirent.h"
#endif

#include "../portability/port_outputs.h"
#include "../portability/port_time.h"
#include "../portability/port_filesystem.h"
#include "engine_support.h"
#include "read_config.h"

const uint32_t COLOUR_BLEND_LOOKUP_OFFSET = 0x4000;
const uint32_t MAP_COLOUR_BLEND_LOOKUP_OFFSET = 0x14000;
constexpr float COLOUR_BLEND_ALPHA = 0.69f;

#include "../utilities/DataFileIO.h"
#include "../engine/ViewPort.h"
#include "../engine/GameBitmap.h"
#include "Type_E9C38_Smalltit.h"
#include "Type_F2C20ar.h"

#if defined(__LP64__) || defined(_WIN64) || (defined(__x86_64__) &&     !defined(__ILP32__) ) || defined(_M_X64) || defined(__ia64) || defined (_M_IA64) || defined(__aarch64__) || defined(__powerpc64__) || defined(__x86_64__) || (UINT_MAX >= 0xffffffffffffffff) || defined (COMPILE_FOR_64BIT)
#define x64_BIT_ENVIRONMENT 1
#else
#define x32_BIT_ENVIRONMENT 1
#endif

#define __CFSHL__(x, y) (x<<y)


#pragma pack (push,1)
typedef struct//lenght 11
{
	int8_t makeUpdate_0;
	uint8_t playerIndex_1[8];
	int8_t action_9;
	int8_t selectedLevel_10;
} type_BYTE_17DE68x;

typedef struct {//lenght 18
	int32_t dword_0;
}type_17ECA0;
#pragma pack (pop)

typedef struct {
	TColor c[256];
	uint8_t data[];
}TcolNext;

#pragma pack(push, 1)
typedef struct //lenght 24
{
	int32_t lastTime_0;
	int16_t posX_4;
	int16_t posY_6;
	int16_t spriteIndex_8;
	int8_t firstSpriteIndex_10;
	int8_t lastSpriteIndex_11;
} type_animStruct3;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct //lenght 24
{
	int16_t diffX_0;
	int16_t diffY_1;
	int16_t absDiffX2_2;
	int16_t absDiffY2_3;
	int16_t maxX_4;
	int16_t maxY_5;
	int16_t beginX_6;
	int16_t beginY_7;
	int16_t secondAdd_8;
	int16_t secondAddY_9;
	int16_t stateX_10;
	int16_t stateY_11;
} type_animStruct;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct //lenght 24
{
	int16_t actX_0;
	int16_t actY_1;
	int16_t beginX_2;
	int16_t beginY_3;
	int16_t maxX_4;
	int16_t maxY_5;
	int16_t begin_6;
	int16_t act_7;
	int16_t act2_8;
	int16_t begin2_9;
	int16_t stateX_10;
	int16_t stateY_11;
} type_animStruct2;
#pragma pack(pop)

#pragma pack (push,1)
typedef struct//lenght 613 // end 17E09D
{
	TColor* palette_17DE38x; // weak
	TcolNext* colorNextTable_17DE3C; // weak//1
	uint8_t* screenBuffer_17DE40; // weak//2
	uint8_t* savedSmalltit_17DE44; // weak//3
	uint8_t* menuSpritesData_17DE48c; // weak//4
	uint8_t* menuData2_17DE4C; // weak
	char* playerNameText_17DE50; // weak
	uint8_t* fontData_17DE54; // weak
	uint8_t* font2Data_17DE58; // weak
	uint8_t* borderBitmap_17DE5C; // weak
	uint8_t* loadBuffer_17DE60; // weak
	uint8_t* gameWorldMap_17DE64; // weak

	/*
	int8_t byte_0
	int8_t array_byte_1[8];
	int8_t byte_9;
	int8_t byte_10;
	*/
	type_BYTE_17DE68x netSessions_17DE68x[8];
	//uint8_t x_BYTE_17DE68x[88]; // fix it -  weak //8*11
	//char x_BYTE_17DE69[1]; //x_BYTE_17DE68x[1] fix it -  weak
	//char x_BYTE_17DE71[1]; //x_BYTE_17DE68x[9] fix it -  weak
	//char x_BYTE_17DE72[78]; //x_BYTE_17DE68x[10] idb
	bitmap_pos_struct2_t* fontTab_17DEC0; // weak
	bitmap_pos_struct2_t* fontTabEnd_17DEC4; // weak
	bitmap_pos_struct2_t* font2Tab_17DEC8; // weak
	bitmap_pos_struct2_t* font2TabEnd_17DECC; // weak
	int cursorBlinkTime_17DED0; // weak
	bitmap_pos_struct2_t* menuSpritesTab_17DED4; // weak
	bitmap_pos_struct2_t* menuSpritesTabEnd_17DED8; // weak
	int fileOffset_17DEDC; // weak
	FILE* fileHandle_17DEE0; // weak
	int16_t mouseX_17DEE4; // weak
	int16_t mouseY_17DEE6; // weak
	char stub0[2];
	char stub1[2];
	__int16 x_WORD_17DEEC; // weak
	__int16 mouseButtons_17DEEE; // weak
	__int16 playerNameLength_17DEF0; // weak
	__int16 prevWizardIndex_17DEF2; // weak
	__int16 wizardIndex_17DEF4; // weak
	__int16 colourMenuState_17DEF6; // weak
	__int16 x_WORD_17DEF8; // weak
	__int16 networkSession_17DEFA; // weak
	__int16 serverIndex_17DEFC; // weak
	__int16 netPlayerCount_17DEFE; // weak
	__int16 lastNetPlayerCount_17DF00; // weak
	uint16_t palMulti_17DF02; // weak
	int16_t savedGameIndex_17DF04; // selected save game number to load/save (set in load/save_game_dialog)
	__int16 scrollBorderSprite_17DF06; // weak
	__int16 cancelSprite_17DF08; // weak
	__int16 cancelHoverSprite_17DF0A; // weak
	__int16 okSprite_17DF0C; // weak
	__int16 okHoverSprite_17DF0E; // weak
	char keyScancode_17DF10; // weak
	char lastKeyChar_17DF11; // weak
	char stuba[1];
	char showHelp_17DF13; // weak
	char xx_BYTE_17DF14[8][43]; // 43*8, used for load_dialog_dialog
	//char x_BYTE_17DF3C[400]; // fix it -  weak//&x_BYTE_17DF14[40]
	//char x_BYTE_17DF3D[400]; // fix it -  weak//&x_BYTE_17DF14[41]
	//char x_BYTE_17DF3E[400]; // idb//&x_BYTE_17DF14[42]
	__int16 x_17E06C; // weak
	__int16 y_17E06E; // weak
	__int16 lastX_17E070; // weak
	__int16 lastY_17E072; // weak
	__int16 x2_17E074; // weak
	__int16 y2_17E076; // weak
	type_animStruct3 mapAnimation_17E078x; // weak [11]
	//__int16 x_WORD_17E07C; // weak unk_17E078x[4]
	//__int16 x_WORD_17E07E; // weak unk_17E078x[6]
	//__int16 x_WORD_17E080; // weak unk_17E078x[8]
	//char x_BYTE_17E082; // weak unk_17E078x[10]
	//char x_BYTE_17E083; // weak unk_17E078x[11]
	type_animStruct mapAnimObject_17E084x; // weak [11]
	char mapAnimState_17E09C; // weak
} type_x_DWORD_17DE38str;
#pragma pack (pop)

typedef struct {
	std::string Message;
	int16_t Duration;
}
Type_Message;

//extern int16_t m_iViewPortX_EA3D0; // weak?langStrings_E9C4C[481]
//extern uint16_t m_uiViewPortWidth_EA3C4; // weak?langStrings_E9C4C[478]

extern type_str_unk_1804B0ar helpPopup_1804B0;
extern __int16 videoMode_180660;
extern uint8_t playersColors_E88E0x[8][3];
extern uint8_t unk_F0A20x[1024];//2c1a20
extern uint8_t m_BackgroundColour_D4B7C; // weak
extern uint8_t m_BackgroundColour_D4B7E; // weak
extern type_entity_0x6E8E* Entities_EA3E4[1001];//2bb3e4

extern uint8_t ColourLookupTable_F6EE0[83456];// (uint8_t*)&x_BYTE_F6EE0_tablesbuff;//animated sprites (offsets at the top: GameBitmap.h needs them)

extern uint8_t* tables_F6EE0;
extern uint8_t* tables2_FAEE0;

extern std::array<uint8_t*, 256> textureAddresses_DDF50; /*= { 0,32 }*/ // weak

const uint16_t TILE_ROWS_COUNT = 21;
const uint16_t TILE_COLUMNS_COUNT = 40;
extern type_E9C38_smalltit terrainTiles_E9C38[TILE_ROWS_COUNT * TILE_COLUMNS_COUNT];

extern type_F2C20ar spriteRender_F2C20;

extern std::string gameDataPath;
extern std::string cdDataPath;
extern std::string highResGraphicsPath;
extern std::string fixedMenuGraphicsPath;

//extern type_17ECA0 str_17ECA0[];
//extern uint8_t x_DWORD_17ECA0[];

extern long oldmillis;

extern std::chrono::time_point<std::chrono::system_clock> m_frameStart;
extern std::chrono::time_point<std::chrono::system_clock> m_lastFrameEnd;
extern float m_fTimeElapsed; // The time that has elapsed so far
extern int m_iFrameCount; // The number of frames that have occurred.
extern float m_fFps; // The frames rendered per second. Needs to be stored to be shown every frame.

extern int readFileStatus_E3E2C;
extern char DisplaySubtitles_D41C1; // weak
extern char SubtitlesOn_D41CE; // weak
extern char* subtitleText_D41D0; // weak
extern uint8_t* chunkStream_17DB50; // weak
extern int x_DWORD_E3890;
extern int mouseInstalled_E3768; // weak
extern char blitLock_E3766; // weak
extern int16_t unk_1806EC; // weak
extern uint16_t cursorWidth_18072C; // weak
extern uint16_t cursorHeight_18072E; // weak
extern uint8_t* cursorData_180730; // weak//351730
extern char* langBuffer_D41BC; // fix it
extern char* langBuffer_D41BC; // fix it
extern int cursorColumn_18073A; // weak

//inputs
extern __int16 mouseRightButton_180744; // weak//351744
extern __int16 mouseLeftButton_180746; // weak//351746
extern __int16 mouseRightButton2_18074A; // weak//35174a
extern __int16 mouseLeftButton2_18074C; // weak//35174c

//basic graphics
extern type_x_DWORD_17DE38str menuState_17DE38;
extern uint8_t* smalltitBuffer_E9C38;

extern int Int386Request_17FF0C;
extern int MscdexCommand_17FF44;
extern uint8_t MinTrackIdx_180471;
extern uint8_t MaxTrackIdx_180472;

extern TColor unk_17D838x[]; // weak
extern uint8_t TileTextureSize_D41B5;

#pragma pack (push,1)
typedef struct {
	bitmap_pos_struct2_t** begin_buffer;
	bitmap_pos_struct2_t** end_buffer;
	uint8_t** dat_buffer;
	bitmap_pos_struct_t** posistruct;
} filearray_struct;

typedef struct {//lenght 10
	int32_t size_0;
	int32_t offset_4;
	int16_t group_8;
}
type_TMAPS00TAB_BEGIN_BUFFER;
#pragma pack (pop)

extern int filearrayindex_POINTERSDATTAB;
extern int filearrayindex_FONTS0DATTAB;
extern int filearrayindex_FONTS1DATTAB;
extern int filearrayindex_ZERO1;
extern int filearrayindex_MSPRD00DATTAB;
extern int filearrayindex_ZERO2;
extern int filearrayindex_HFONT3DATTAB;
extern int filearrayindex_ZERO3;
extern int filearrayindex_BUILD00DATTAB;
extern int filearrayindex_ZERO4;

extern uint8_t* ZERO_BUFFER;
extern bitmap_pos_struct2_t* ZERO_BUFFER_PST2;

extern uint8_t* SEARCH_BEGIN_BUFFER;
extern uint8_t* SEARCH_END_BUFFER;
extern uint8_t* FONTS0DAT_BEGIN_BUFFER;
extern bitmap_pos_struct2_t* FONTS0TAB_BEGIN_BUFFER;
extern bitmap_pos_struct2_t* FONTS0TAB_END_BUFFER;
extern uint8_t* FONTS1DAT_BEGIN_BUFFER;//2baa94
extern bitmap_pos_struct2_t* FONTS1TAB_BEGIN_BUFFER;//2bab24
extern bitmap_pos_struct2_t* FONTS1TAB_END_BUFFER;//2bab04
extern type_TMAPS00TAB_BEGIN_BUFFER* str_TMAPS00TAB_BEGIN_BUFFER;
//uint8_t* TMAPS00TAB_BEGIN_BUFFER;//2c7ed0
extern TColor* str_PALDATA_BEGIN_BUFFER;//2bb3c8
extern TColor* str_PALMEM_BEGIN_BUFFER;//6d654d
extern uint8_t* POINTERSDAT_BEGIN_BUFFER;//2bc390
extern bitmap_pos_struct2_t* POINTERSTAB_BEGIN_BUFFER;//2bc394
extern bitmap_pos_struct2_t* POINTERSTAB_END_BUFFER;//2bc388

extern uint8_t* BUILD00DAT_BEGIN_BUFFER;
extern bitmap_pos_struct2_t* BUILD00TAB_BEGIN_BUFFER;
extern bitmap_pos_struct2_t* BUILD00TAB_END_BUFFER;

extern uint8_t* ETEXT_BEGIN_BUFFER;
extern uint8_t* FTEXT_BEGIN_BUFFER;
extern uint8_t* GTEXT_BEGIN_BUFFER;
extern uint8_t* ITEXT_BEGIN_BUFFER;

extern uint8_t* BLOCK16DAT_BEGIN_BUFFER;
extern uint8_t* BLOCK32DAT_BEGIN_BUFFER;

extern uint8_t* BSCREEN_BEGIN_BUFFER;
extern uint8_t* BSCREEN_END_BUFFER;

extern uint8_t* PALD0DAT_BEGIN_BUFFER;
extern uint8_t* PALD0DAT2_BEGIN_BUFFER;

extern uint8_t* WSCREEN_BEGIN_BUFFER;
extern uint8_t* WSCREEN_END_BUFFER;

//uint8_t* BSCREEN2_BEGIN_BUFFER;
extern uint8_t* BSCREEN2_END_BUFFER;

extern uint8_t* MSPRD00DAT_BEGIN_BUFFER;
extern bitmap_pos_struct2_t* MSPRD00TAB_BEGIN_BUFFER;
extern bitmap_pos_struct2_t* MSPRD00TAB_END_BUFFER;

extern uint8_t* HSPRD00DAT_BEGIN_BUFFER;
extern bitmap_pos_struct2_t* HSPRD00TAB_BEGIN_BUFFER;
extern bitmap_pos_struct2_t* HSPRD00TAB_END_BUFFER;

extern uint8_t* HFONT3DAT_BEGIN_BUFFER;
extern bitmap_pos_struct2_t* HFONT3TAB_BEGIN_BUFFER;
extern bitmap_pos_struct2_t* HFONT3TAB_END_BUFFER;

extern uint8_t* CLRD0DAT_BEGIN_BUFFER;

extern int cursorScreenIndex2_1806F4; // weak

extern int help_VGA_type_resolution;

extern filearray_struct filearray_2aa18c[];

extern bitmap_pos_struct_t* posistruct1;//fix it
extern bitmap_pos_struct_t* posistruct2;//fix it
extern bitmap_pos_struct_t* posistruct3;//fix it
extern bitmap_pos_struct_t* posistruct4;//fix it
extern bitmap_pos_struct_t* posistruct5;//fix it
extern bitmap_pos_struct_t* posistruct6;//fix it
extern bitmap_pos_struct_t* posistruct7;//fix it
extern bitmap_pos_struct_t* posistruct8;//fix it
extern bitmap_pos_struct_t* posistruct9;//fix it
extern bitmap_pos_struct_t* posistruct10;//fix it
extern bitmap_pos_struct_t* posistruct11;//fix it

extern bitmap_pos_struct_t* fontSprites_EA3D4; // weak

extern Pathstruct xasearchd_2bac30;
#define psxasearchd_2bac30 0
extern Pathstruct xafonts0dat;
#define psxafonts0dat 1
extern Pathstruct xafonts0tab;
#define psxafonts0tab 2
extern Pathstruct xafonts1dat;
#define psxafonts1dat 3
extern Pathstruct xafonts1tab;
#define psxafonts1tab 4
extern Pathstruct xadatatmaps00tab;
#define psxadatatmaps00tab 5
extern Pathstruct xapaldata;
#define psxapaldata 6
extern Pathstruct xapalmem;
#define psxapalmem 7
extern Pathstruct xadatapointersdat;
#define psxadatapointersdat 8
extern Pathstruct xadatapointerstab;
#define psxadatapointerstab 9
extern Pathstruct xazero;
#define psxazero0 10
extern Pathstruct xadatabuild00dat;
#define psxadatabuild00dat 11
extern Pathstruct xadatabuild00tab;
#define psxadatabuild00tab 12
//zero
#define psxazero1 13
extern Pathstruct xadataetextdat;
#define psxadataetextdat 14
//zero
#define psxazero2 15
extern Pathstruct xadataftextdat;
#define psxadataftextdat 16
//zero
#define psxazero3 17
extern Pathstruct xadatagtextdat;
#define psxadatagtextdat 18
//zero
#define psxazero4 19
extern Pathstruct xadataitextdat;
#define psxadataitextdat 20
//zero
#define psxazero5 21
extern Pathstruct xadatablock16dat;
#define psxadatablock16dat 22
extern Pathstruct xadatablock32dat;
#define psxadatablock32dat 23
//zero
#define psxazero6 24
extern Pathstruct xabscreen;
#define psxabscreen 25
extern Pathstruct xadatapald0dat;
#define psxadatapald0dat 26
//zero
#define psxazero7 27
extern Pathstruct xawscreen_351628;
#define psxawscreen_351628 28
extern Pathstruct xabscreen2;
#define psxabscreen2 29

extern Pathstruct xadatapald0dat2;
#define psxadatapald0dat2 30
//zero
#define psxazero8 31
extern Pathstruct xadatamsprd00dat;
#define psxadatamsprd00dat 32
extern Pathstruct xadatamsprd00tab;
#define psxadatamsprd00tab 33
//zero
#define psxazero9 34
extern Pathstruct xadatahsprd00dat;
#define psxadatahsprd00dat 35
extern Pathstruct xadatahsprd00tab;
#define psxadatahsprd00tab 36
extern Pathstruct xadatahfont3dat;
#define psxadatahfont3dat 37
extern Pathstruct xadatahfont3tab;
#define psxadatahfont3tab 38
//zero
#define psxazero10 39
extern Pathstruct xadataclrd0dat;
#define psxadataclrd0dat 40
//zero
#define psxazero11 41
extern Pathstruct xadataspellsdatx;
#define psxadataspellsdat 42
//zero
#define psxazero12 43
extern Pathstruct xadatalang;
#define psxadatalangbuffer 44
//zero
#define psxazero13 45
extern Pathstruct xadatatables;
#define psxadatalangbuffer2 46
//zero
#define psxazero14 47

extern axis_2d mouse_E3760;
extern uint8_t* ptrMemoryBuffer_E9C3C; // weak
extern type_SPELLS_BEGIN_BUFFER_str SPELLS_BEGIN_BUFFER_str[];

extern int16_t cursorRows_1806EE; // weak

extern uint8_t* ptrScreenPos_180708; // weak
extern uint8_t* ptrCursorBitmapPos_18070C; // weak
extern uint8_t* cursorBackgroundPtr_180714; // weak
extern uint8_t* cursorBackgroundPtr2_180718; // weak

extern uint8_t* cursorBackground2_1806F0; // weak

extern __int16 cursorRow_180738; // weak

extern uint8_t* cursorBackground_180700; // weak

extern int cursorScreenIndex2_1806F4; // weak
extern int16_t cursorVisibleWidth_1806FC; // weak
extern int16_t cursorVisibleHeight_1806FC; // weak
extern uint8_t* cursorBackground_180700; // weak
extern int cursorScreenIndex_180704; // weak

extern int clipHeight_180644; // weak
extern int clipWidth_180648; // weak

extern int16_t cursorX_1806F8; // weak
extern int16_t cursorY_1806F8; // weak

extern int cursorDrawn_E3758; // weak

extern int cursorParam_180734; // weak
extern int cursorColumn_18073A; // weak

extern int viewportY_180650; // weak

extern int viewportHeight_180630; // weak
extern int viewportWidth_180634; // weak

extern int viewportX_18063C; // weak

extern __int16 drawFlags_E36D4; // weak

extern type_TMAPS00TAB_BEGIN_BUFFER* str_TMAPS00TAB_BEGIN_BUFFER;

extern uint8_t* Zero_pointer;

volatile extern int16_t GameTimerTurn_17DB54; // 34EB54

extern uint32_t MicrosecondsPerSecond_F4240;

extern std::vector<Type_Message*>* m_Messages;

constexpr uint32_t kTerrainAtlasId = 1024;
constexpr uint32_t kSkyId = 1025;

constexpr int DlcFirstTmap = 0x211, DlcTmapCount = 64; // behind those of the games
extern std::array<uint16_t, DlcFirstTmap + DlcTmapCount> m_spriteFrameCount; // MC2 504 tmaps, MC1 211h, DLC
// the tile size of the terrain atlas sent to the HW renderer (UpdateTileTextures); 0 = none yet. It can be bigger than
// the game's TileTextureSize_D41B5 (MC1 high-res: 128px tiles, the game in 32px), the renderer scales by the ratio
extern uint32_t terrainAtlasTileSize;

bool DefaultResolutions();

// A resolution that isn't 320x200 or 640x480 lays the UI out to the screen (the HD layout: !DefaultResolutions()).
// Narrower than 640 it uses the low res UI (videoMode_180660 == 1: the MSPRD sprites and FONTS0), whose coordinates
// are doubled (640-based) and halved when drawn, so the layout works in UiScreenWidth/Height, not the screen's pixels.
extern bool lowResScaledUi;    // set while in a level in this mode
extern bool anaglyphMode;      // F11: the hardware renderer draws both eyes, combined red / cyan (AnaglyphRenderer)
bool UseLowResScaledUi();      // the game resolution asks for it
int UiScreenWidth();           // the screen in the UI's coordinates: pixels, doubled in the low res UI
int UiScreenHeight();
void SetLowResScaledUiScreen(); // the screen at the game resolution with the low res UI (Graphics.cpp)
bool IsDefaultResolution(int width, int height);
bool IsDefaultResolution320(int width, int height);
bool IsDefaultResolution640(int width, int height);

void FreeMem_83E80(uint8_t* a1);

x_DWORD x_outp(x_DWORD, char);// weak
x_DWORD x_inp(x_DWORD);// weak
void stub_fix_it();
void* Malloc_83CD0(size_t a1);
void qmemcpy(void* dest, void* src, size_t size);
int FreeMem_9D490(void* a1, int a2);
int x_free(void* ptr);
void* Malloc_83D70(int a1);

void __writegsx_WORD(unsigned long Offset, unsigned short Data);
void __writegsx_DWORD(unsigned long Offset, unsigned long Data);
unsigned long __readgsx_DWORD(unsigned long Offset);
unsigned char __readgsx_BYTE(unsigned long Offset);
unsigned short __readgsx_WORD(unsigned long Offset);
unsigned     int x__readeflags(void);
void x__writeeflags(unsigned Value);
unsigned int x__getcallerseflags(void);

//language
extern char* langStrings_E9C4C[]; // idb

void dbgfprintf(FILE* file, const char* format, ...);

x_DWORD dos_read(FILE*, char, x_DWORD, x_DWORD, char*);

long GetFileLenght_9DE20(char* filename);
uint8_t* ReadFile_9DEA0(char* filename, uint8_t* buffer);

FILE* x_open(char* path, int pmodex);

int GetLxExecutableMemorySize_9D770(char* a1, char a2);
int ReadFromFileOrMemory_9D380(FILE* a1, int a2, char a3, uint8_t* a4x, int a5);//27e380

char x_toupper(char inputchar);
int32_t /*__cdecl*/ x_tolower(int32_t);// weak

//graphics basics - move it later to basic graphics
void ClearSubtitleImageMemory_2EC30();
void StartSubtitles_2EB60();
void DrawSubtitleTextWithBorder_2EBB0(char* textString);
void DrawTextWithBoarder_7FCB0(char* textString, int32_t a3, int32_t a4, int a5, uint8_t a6, unsigned __int8 a7, uint32_t a8);//560cb0
void DrawBitmap640_7C120(int16_t posx, int16_t posy, bitmap_pos_struct_t tempstr);
uint8_t GetPaletteIndex_5BE80(TColor* a1x, uint8_t a2, uint8_t a3, uint8_t a4);
void DrawTextBackground_7C140(int16_t a1, int16_t a2, int16_t a3, int16_t a4, uint8_t a5);
void SetSubtitleColourAndRedraw_2EC90(char a1);
uint32_t DrawText_7FAE0(char* text, int16_t x, int16_t width, int16_t posy, uint8_t color);
void VgaBlit320_90478(uint8_t maxFps = 0);
void VgaBlit640_75200(uint16_t height, uint8_t maxFps = 0);
uint8_t GetLetterHeight_6FC30();
void DrawBitmap_2BB40(int16_t posx, int16_t posy, bitmap_pos_struct_t temposstr, uint8_t scale = 1);

void GetFont_6FC50(__int16 a1);//250c50
uint8_t GetLetterWidth_6FC10();
unsigned int DrawTextCentred_6FC80(char* a1, __int16 a2, __int16 a3, __int16 a4, unsigned __int8 a5);
void CopyAndShiftFrom17DB50_75D70(uint8_t* a1, uint32_t count);
void DrawLine_2BC80(int16_t posStartX, int16_t posStartY, int16_t posEndX, int16_t posEndY, uint8_t colorIdx);
void DrawText_2BC10(const char* textbuffer, int16_t posx, int16_t posy, uint8_t color, uint8_t scale = 1);//20cc10
void SetFrameStart(std::chrono::system_clock::time_point frameStart);
std::chrono::duration<double, std::milli> CalculateTimeDelta();
void VGA_CalculateAndPrintFps(int x, int y, float timeDelta);
void AddMessage(Type_Message* message);
void ClearMessages();
void VGA_DrawMessages();
void VGA_DrawPlayerCoordData(int x, int y);
void VGA_BlitAny(uint8_t maxFps = 0);
void LockFps(uint8_t maxFps);
void SetMouseMinMax_6EF10(__int16 a1, signed __int16 a2, __int16 a3, signed __int16 a4);
void DrawText_7FB90(char* textbuffer, int16_t posx, int16_t posy, uint8_t color);
void DrawCursorIfEnabled_8CACD();
void DrawBitmap320_8F8B0(int16_t posx, int16_t posy, bitmap_pos_struct_t temppstr, uint8_t scale = 1);
void DrawBitmap640_8F8E8(int16_t posx, int16_t posy, bitmap_pos_struct_t temppstr, uint8_t scale = 1);
void DrawLineLowRes_90164(int16_t posStartX, int16_t posStartY, int16_t posEndX, int16_t posEndY, uint8_t colorIdx);
void DrawLineHighRes_901E4(int16_t posStartX, int16_t posStartY, int16_t posEndX, int16_t posEndY, uint8_t colorIdx);
void DrawTextRaw_6F940(const char* textbuffer, int posx, int posy, uint8_t color, uint8_t scale = 1);//250940
void DrawBitmapWithColour640_72C40(int16_t posx, int16_t posy, bitmap_pos_struct_t a3, uint8_t color, uint8_t scale = 1);
void DrawCursor_8C635();
void DrawBitmapFinal_8F935(uint8_t width, uint8_t height, uint16_t tiley, int tilex, uint8_t* texture, uint8_t setbyte, char a6, uint8_t scale);
void DrawBitmapFinalUnscaled_8F920(uint8_t a1byte1, uint8_t a1byte2, int16_t posx, int16_t posy, uint8_t* a4, unsigned __int8 a5, char a6);

signed int GetTrueWizardNumber_61790(signed int inputnumber);

void Convert_from_shadow_D41A0_BYTESTR_0(type_shadow_D41A0_BYTESTR_0* from, type_D41A0_BYTESTR_0* to);
void Convert_to_shadow_D41A0_BYTESTR_0(type_D41A0_BYTESTR_0* from, type_shadow_D41A0_BYTESTR_0* to);
void Convert_to_shadow_str_E2A74(const type_array_str_E2A74 &from, type_shadow_str_E2A74* to);

void InstallPaletteAndMouseMinMax_417A0();
unsigned long j___clock();

void SetPlayerLocation(uint16_t x, uint16_t y, int16_t z, int16_t pitch, int16_t roll, int16_t yaw);

extern filearray_struct fonts_E9B20[4];
void fix_sub_9A0FC_wait_to_screen_beam(int32_t delay = 10);

