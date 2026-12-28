#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <vector>
#include <filesystem>
#include <cstdlib>

#ifdef _MSC_VER
    #include <direct.h>  
    #include <io.h>  
    #include <windows.h>
    #include "../portability/dirent-x.h"
#else
    #include "dirent.h"
#endif

#include "../portability/Config.h"
#include "../portability/LookingGlassBridge.h"
#include "../portability/port_time.h"
#include "../portability/port_filesystem.h"
#include "../portability/port_sdl_sound.h"
#include "../portability/MouseInputMapping.h"
#include "../portability/KeyboardInputMapping.h"
#include "../engine/CommandLineParser.h"
#include "../utilities/Maths.h"
#include "defs.h"

#ifndef READ_CONFIG
#define READ_CONFIG

constexpr int MAX_VIEW_GRID = 16;

// Horizontal alignment of an in-game UI element on the screen
enum class UiAlignment
{
	Left,
	Center,
	Right
};

// Where an in-game UI element sits on the screen: aligned to the left, center or right, then moved by the margins
// (in screen pixels). Only used when not at the default 320x200 / 640x480 resolutions
struct UiElementLayout
{
	UiAlignment alignment = UiAlignment::Left;
	int marginX = 0;   // from the aligned edge (left/right), or from the middle (center, + = right)
	int marginY = 0;   // down from the top (top bar, spell icons) or up from the bottom (spell menu)
};

// the folders of a game: the install folder and the folder of the CD files
struct GamePaths
{
	std::string m_GameFolder;
	std::string m_CdFolder;
};

bool SetConfig();
extern GamePaths magicCarpetPaths;
extern GamePaths hiddenWorldsPaths;
// MC1 / HW: whether the game uses its graphics folders (the "enabled" of its paths in the config)
struct Mc1GraphicsUses
{
	bool m_HighResGraphics = false;
	bool m_FixedMenuGraphics = false;
};
extern Mc1GraphicsUses magicCarpetUses;
extern Mc1GraphicsUses hiddenWorldsUses;
extern std::string magicCarpetHighResGraphicsFolder;  // MC1 / HW: highResGraphicsFolder of the game in the config
extern std::string hiddenWorldsHighResGraphicsFolder;
extern std::string magicCarpetFixedMenuGraphicsFolder;  // MC1 / HW: fixedMenuGraphicsFolder of the game in the config
extern std::string hiddenWorldsFixedMenuGraphicsFolder;
std::vector<Maths::Zone> ReadZones(std::vector<Maths::Zone> zonesArray);
UiAlignment ParseUiAlignment(std::string alignment, UiAlignment defaultAlignment);
UiElementLayout ReadUiElementLayout(const Config::Settings::UiElement& element, UiAlignment defaultAlignment);
extern int config_skip_screen;
extern int texturepixels;
extern std::string gameLanguage; // all the games: language of config.json (Config.h GameLanguages), empty: not chosen yet
// the language chosen in a game, for all of them: into gameLanguage and config.json
void SaveGameLanguage(const std::string& code);
extern int maxGameFps; // all the games (MC2, MC1 and Hidden Worlds): max frames per second in the game, 0 unlocked
extern int mc1EntityLimit; // MC1 / HW: the number of the entities, 1000 the original, up to 32767
extern bool mc1SpellMenu;   // MC1 / HW: Ctrl in flight shows the spell menu (as MC2)
extern bool mc1FollowFix; // MC1 / HW: the fixed creature chain (not in the regressions and the DOSBox input)
extern bool mc1Enhanced; // MC1 / HW: mc1Mode enhanced, false classic (not in the regressions and the DOSBox input)
extern bool mc1FarActive; // MC1 / HW: mc1FarActive of config.json
extern bool mc1FarReflectionsOption; // MC1 / HW: mc1FarReflections of config.json
extern bool mc1MapEdgeFlags; // MC1 / HW: mc1MapEdgeFlags of config.json
extern bool mc1MapDiscs; // MC1 / HW: mc1MapDiscs of config.json
extern bool mc2MapEdgeFlags; // MC2 and its DLC: mc2MapEdgeFlags of config.json
extern bool mc2MapDiscs; // MC2 and its DLC: mc2MapDiscs of config.json
extern bool mc2LargeMapScreen; // MC2 and its DLC: mc2LargeMapScreen of config.json
extern bool mc1ContinuousManaBars; // MC1 / HW: mc1ContinuousManaBars of config.json
extern int menuFps; // the menus of both games (config.json game menuFps), 0 unlocked
extern int displayIndex;
extern int windowResWidth;
extern int windowResHeight;
extern int gameResWidth;
extern int gameResHeight;
extern int gameUiScale;
extern int mapEntityScale;
extern bool maintainAspectRatio;
extern bool startWindowed;
extern bool bigTextures;
extern bool bigSprites;
extern bool fixedMenuGraphics;
extern bool fixedTmaps;
extern bool extendedFonts;
extern bool sky;
extern bool reflections;
extern bool dynamicLighting;
extern int viewDistanceScale;
extern float fogScale;
extern int interpolationFps;
extern bool openGLRender;
extern float sizePercentToThreadRender;
extern float sizePercentToThreadRenderSprites;
extern bool multiThreadedRender;
extern int numberOfRenderThreads;
extern bool assignToSpecificCores;
extern bool bilinearFiltering;
extern int antiAliasing;   // MSAA samples, 0 = off
extern bool lookingGlassEnabled;
extern int viewRows;
extern int viewColumns;
extern int viewSpacing;
extern int viewConvergence;
extern bool lookingGlassDisplay;
extern LookingGlassDevice lookingGlassDevice;
extern uint8_t anaglyphLeftColour[3];    // the anaglyph glasses' lenses (F11 in game), rgb 0 - 255
extern uint8_t anaglyphRightColour[3];
extern float anaglyphGhostReduction;   // 0 - 0.5: how much of the other eye each lens lets through, cancelled out
bool ParseHexColour(const std::string& text, uint8_t rgb[3]);
extern bool openXREnabled;   // a VR headset through OpenXR (OpenXRRenderer)
extern int openXREyeSeparation;       // the eye cameras apart, in map units (256 a tile)
extern float openXREyeCentreOffset;   // added to each eye's straight ahead, a fraction of its width, + towards the nose
extern bool openXRSwapEyes;           // the left eye's image to the right eye and back
extern float openXRHudDistance;       // the HUD's panel in front of the head, in metres (0.3 - 20)
extern float openXRHudAngle;          // how wide the HUD's panel looks, in degrees (20 - 120)
extern float openXRCarpetHeight;     // the carpet under the player, in metres below the eyes (0: none, up to 3)

extern bool invertYAxis;
extern bool invertXAxis;
extern float mouseScaleX;
extern float mouseScaleY;
extern bool disableLRButtonsMenuOpen;
extern bool disableLRKeyRoll;
extern UiElementLayout topBarLayout;     // the mini-map and the health/mana bars
extern UiElementLayout spellIconsLayout; // the selected left/right spell icons
extern UiElementLayout spellMenuLayout;  // the spell selection menu at the bottom

#define   GAMEPAD_ITEM_DISABLED  0x0
#define    GAMEPAD_ITEM_ENABLED  0x1
#define   GAMEPAD_AXIS_INVERTED  0x2

struct gamepad_config {
	uint16_t axis_yaw;
	uint16_t axis_pitch;
	uint16_t axis_long;
	uint16_t axis_trans;
	uint16_t axis_nav_ns;
	uint16_t axis_nav_ew;
	uint16_t axis_fire_R;
	uint16_t axis_fire_L;
	uint8_t axis_yaw_conf;
	uint8_t axis_pitch_conf;
	uint8_t axis_long_conf;
	uint8_t axis_trans_conf;
	uint8_t axis_nav_ns_conf;
	uint8_t axis_nav_ew_conf;
	uint8_t axis_fire_R_conf;
	uint8_t axis_fire_L_conf;
	std::vector<Maths::Zone> axis_yaw_sensitivity;
	uint16_t axis_yaw_dead_zone;
	std::vector<Maths::Zone> axis_pitch_sensitivity;
	uint16_t axis_pitch_dead_zone;
	uint16_t axis_long_dead_zone;
	uint16_t axis_trans_dead_zone;
	uint16_t axis_long_nav_dead_zone;
	uint16_t axis_trans_nav_dead_zone;
	uint16_t trigger_dead_zone;
	uint16_t hat_nav;
	uint16_t hat_mov;
	uint8_t hat_mov_conf;
	uint8_t hat_nav_conf;
	uint16_t controller_id;
	uint16_t button_spell;
	uint16_t button_minimap;
	uint16_t button_fire_L;
	uint16_t button_fire_R;
	uint16_t button_fwd;
	uint16_t button_back;
	uint16_t button_pause_menu;
	uint16_t button_esc;
	uint16_t button_menu_select;
	bool haptic_enabled;
	uint16_t haptic_gain_max;
};

typedef struct gamepad_config gamepad_config_t;
extern gamepad_config_t gpc;

#endif //READ_CONFIG
