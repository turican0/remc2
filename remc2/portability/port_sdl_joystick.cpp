
// support for gamepads and joysticks
//
// adds configurable game specific controls to be bound to axes, buttons and hats present on a controller
// see README_controllers for sample configurations
// this implementation basically simulates mouse moves and key presses
//
// tested with Logitech Attack 3, Logitech Extreme PRO 3D and XBOX Elite Series 2
//
// author: Petre Rodan, 2023

#include <cstdint>
#include <stdio.h>

#include <SDL2/SDL.h>"

#include "../shared/EventDispatcher.h"
#include "../engine/Basic.h"
#include "../engine/sub_main_mouse.h"
#include "../engine/read_config.h"
#include "../utilities/Maths.h"
#include "port_sdl_vga_mouse.h"
#include "port_sdl_joystick.h"

SDL_Joystick *m_gameController = NULL;
SDL_Haptic *m_haptic = NULL;

#define              JOY_MIN_X  0   ///< minimum bounds for mouse position value for x axis
#define              JOY_MIN_Y  0   ///< minimum bounds for mouse position value for y axis
#define            JOY_NAV_INC  4   ///< coefficient that defines how many pixels to skip while navigating a menu

#define       GP_FLIGHT_UPDATE  0x1 ///< bitflag set if the axes controlling flight are out of the stick dead zone
#define          GP_NAV_UPDATE  0x2 ///< bitflag set if the axes controlling navigation are out of the stick dead zone
#define          GP_MOV_UPDATE  0x4 ///< bitflag set if the axes controlling movement are out of the stick dead zone

#define GP_MAX_KEY_RELEASE_ANN  4   ///< maximum number of key release announcements

///< structure that defines the current gamepad state ad it's simulated output
struct gamepad_state {
	int32_t x;                      ///< currently simulated x mouse position
	int32_t y;                      ///< currently simulated y mouse position
	int32_t rest_x;                 ///< mouse x position to use when the stick is in the rest position (or dead zone)
	int32_t rest_y;                 ///< mouse y position to use when the stick is in the rest position (or dead zone)
	int32_t max_x;                  ///< maximum bounds for mouse position on the x axis based on current scene (sometimes we get garbage values here from upstream)
	int32_t max_y;                  ///< maximum bounds for mouse position on the y axis based on current scene (sometimes we get garbage values here from upstream)
	uint8_t dead_zone_announced;    ///< slow infinite spin mitigation when joystick is in the resting position while in the flying window
	uint8_t mov_key_announced;      ///< counter of consecutive setPress(false, KEY) requests 
	uint8_t initialized;            ///< gamepad was initialized and it's ready to be queried
	Scene scene_id;                 ///< current scene displayed by the recode. one of SCENE_PREAMBLE_MENU, SCENE_FLIGHT, SCENE_FLIGHT_MENU
	uint8_t nav_mode;               ///< true during menu navigation
	uint8_t last_trig_fire_R;       ///< detection of movement based on the right trigger button's axis value
	uint8_t last_trig_fire_L;       ///< detection of movement based on the left trigger button's axis value
	int32_t mouse_x;                ///< last seen real mouse x position
	int32_t mouse_y;                ///< last seen real mouse y position
	uint8_t mouse_buttons;          ///< mouse buttons held by the joystick: 0x2 left, 0x8 right
	uint8_t trig_fire_R_button;     ///< mouse button the right trigger pressed (0x2 or 0x8), the one it releases. 0 none
	uint8_t trig_fire_L_button;     ///< mouse button the left trigger pressed (0x2), the one it releases. 0 none
};
typedef struct gamepad_state gamepad_state_t;

///< structure that defines the mouse pointer position
struct pointer_sys {
	int16_t x;
	int16_t y;
};
typedef struct pointer_sys pointer_sys_t;

///< hat position data
struct vec1d {
	int16_t x;                      ///< bitwise flags. SDL_HAT_UP | SDL_HAT_DOWN | SDL_HAT_LEFT | SDL_HAT_RIGHT or 0
	uint8_t x_conf;                 ///< bitwise flags. cound be 0 or a combination of GAMEPAD_AXIS_INVERTED | GAMEPAD_ITEM_ENABLED
};
typedef struct vec1d vec1d_t;

///< axis position data
struct vec2d {
	int16_t x;                      ///< x axis value [-32767..32768]
	int16_t y;                      ///< y axis value [-32767..32768]
	uint8_t x_conf;                 ///< bitwise flags. cound be 0 or a combination of GAMEPAD_AXIS_INVERTED | GAMEPAD_ITEM_ENABLED
	uint8_t y_conf;                 ///< bitwise flags. cound be 0 or a combination of GAMEPAD_AXIS_INVERTED | GAMEPAD_ITEM_ENABLED
};
typedef struct vec2d vec2d_t;

///< force-feedback subsystem state
struct haptic_state {
	uint8_t enabled;                ///< if subsystem is currently enabled
	uint8_t initialized;            ///< subsystem initialized and ready
	uint8_t rumble;                 ///< rumble is initialized
	uint8_t rumble_trig;            ///< rumble trigger is present
	uint32_t cap;                   ///< controller capabilities
	int quake;                      ///< quake effect identifier
};
typedef struct haptic_state haptic_state_t;

gamepad_state_t gps = {};
haptic_state_t hs = {};

SDL_JoystickID m_gameControllerInstanceId = -1;
bool m_gamepadVr = false;        ///< the open joystick is the VR headset's controllers (OpenXRControllers)
bool m_gamepadSdlClosed = false; ///< gamepad_sdl_close was called: no joystick is opened again

#define      GP_VR_TAKE_OVER  0.02f  ///< how far (of the screen's size) a VR controller must move to take the pointer back

///< the VR controllers as a mouse, outside flight
struct vr_pointer_state {
	gamepad_vr_hit_t hits[GP_VR_HANDS]; ///< where the hands point this frame
	bool trigger[GP_VR_HANDS];      ///< triggers pulled the last time
	bool taking[GP_VR_HANDS];       ///< the trigger is held from the pull that took the pointer: that pull is not a click
	int hand;                       ///< the hand that moves the pointer
	bool waiting;                   ///< something else moved the pointer: it stays until the hand moves away from the anchor
	float anchor_x;
	float anchor_y;
};
typedef struct vr_pointer_state vr_pointer_state_t;

vr_pointer_state_t vrp = { {}, {}, {}, GP_VR_RIGHT, false, 0.0f, 0.0f };

void haptic_open(void)
{
	if (gpc.haptic_enabled && (SDL_InitSubSystem(SDL_INIT_HAPTIC) == 0) && SDL_JoystickIsHaptic(m_gameController)) {
		m_haptic = SDL_HapticOpenFromJoystick(m_gameController);
		if (m_haptic == NULL) {
			Logger->info("unable to init force feedback. SDL Error: {}", SDL_GetError() );
		} else {
			hs.cap = SDL_HapticQuery(m_haptic);
			hs.rumble = SDL_HapticRumbleSupported(m_haptic);
#ifdef _MSC_VER
			hs.rumble_trig = SDL_JoystickHasRumbleTriggers(m_gameController);
#endif
			hs.initialized = 1;
			hs.enabled = 1;
			haptic_load_effects();
			if (hs.rumble) {
				if (SDL_HapticRumbleInit(m_haptic) < 0) {
					hs.rumble = 0;
				}
			}
			if (hs.cap & SDL_HAPTIC_GAIN) {
				SDL_HapticSetGain(m_haptic, gpc.haptic_gain_max);
			}
			Logger->info("found haptic support (cap {}), effect cnt {}, rumble {}, rumble_trig {}", hs.cap, SDL_HapticNumEffects(m_haptic), hs.rumble, hs.rumble_trig);
		}
	}
}

void gamepad_open(const int device_index)
{
	if (m_gameController != NULL) {
		return;
	}

	m_gameController = SDL_JoystickOpen(device_index);
	if (m_gameController == NULL) {
		Logger->debug("joystick/gamepad {} could not be opened. SDL Error: {}", device_index, SDL_GetError() );
		return;
	}

	m_gameControllerInstanceId = SDL_JoystickInstanceID(m_gameController);
	Logger->info("Found '{}' joystick (device {}, instance {})", SDL_JoystickName(m_gameController), device_index, m_gameControllerInstanceId);
	gps.initialized = 1;
	gps.last_trig_fire_R = 0;
	gps.last_trig_fire_L = 0;
	haptic_open();
}

void gamepad_close(void)
{
	if (m_haptic) {
		SDL_HapticClose(m_haptic);
		m_haptic = NULL;
	}
	hs = {};

	if (m_gameController) {
		SDL_JoystickClose(m_gameController);
		m_gameController = NULL;
	}
	m_gameControllerInstanceId = -1;
	gps.initialized = 0;
}

/// \brief initialization of the SDL joystick subsystem
void gamepad_sdl_init(void)
{
	if (SDL_InitSubSystem(SDL_INIT_JOYSTICK) < 0) {
		Logger->error("SDL joystick could not be initialized! SDL_Error: {}", SDL_GetError());
		return;
	}

	if (SDL_JoystickEventState(SDL_ENABLE) != 1) {
		Logger->error("unable to initialize joystick/gamepad events. SDL Error: {}", SDL_GetError() );
		return;
	}

	std::function<void(Scene)> callBack = set_scene;
	EventDispatcher::I->RegisterEvent(new Event<Scene>(EventType::E_SCENE_CHANGE, callBack));

	std::function<void(uint32_t, uint32_t)> resCallBack = OnResolutionChanged;
	EventDispatcher::I->RegisterEvent(new Event<uint32_t, uint32_t>(EventType::E_RESOLUTION_CHANGE, resCallBack));

	if (gpc.controller_id < SDL_NumJoysticks()) {
		gamepad_open(gpc.controller_id);
	} else {
		Logger->debug("joystick/gamepad {} not detected ({} connected)", gpc.controller_id, SDL_NumJoysticks());
	}
}

/// \brief cleanup of the SDL joystick subsystem, to be used only on program exit
void gamepad_sdl_close(void)
{
	gamepad_close();
	m_gamepadVr = false;
	m_gamepadSdlClosed = true;
}

/// \brief the VR headset's controllers became a (virtual) joystick: it is used in place of the configured gamepad
/// \param device_index the virtual joystick's device index
void gamepad_vr_attach(const int device_index)
{
	if (m_gamepadSdlClosed) {
		return;
	}
	if (m_gameController != NULL) {
		gamepad_release_all();
		gamepad_close();
	}
	gamepad_open(device_index);
	m_gamepadVr = (m_gameController != NULL);
}

/// \brief the VR headset's controllers' joystick is gone: back to the configured gamepad, if it is there
void gamepad_vr_detach(void)
{
	if (!m_gamepadVr) {
		return;
	}
	m_gamepadVr = false;
	gamepad_vr_pointer(nullptr);
	if (EventDispatcher::I != nullptr) {
		gamepad_release_all();
	}
	gamepad_close();
	if (!m_gamepadSdlClosed && (gpc.controller_id < SDL_NumJoysticks())) {
		gamepad_open(gpc.controller_id);
	}
}

/// \brief where the VR headset's controllers point, each frame. it is used by the next gamepad_event_mgr()
/// \param hits one per hand (GP_VR_LEFT, GP_VR_RIGHT), or nullptr when none points at the screen
void gamepad_vr_pointer(const gamepad_vr_hit_t *hits)
{
	for (int i = 0; i < GP_VR_HANDS; i++) {
		vrp.hits[i] = (hits != nullptr) ? hits[i] : gamepad_vr_hit_t{ false, false, 0.0f, 0.0f, INT16_MIN };
	}
}

/// \brief the hand whose VR controller moves the mouse pointer (its beam is shown in the headset)
/// \return GP_VR_LEFT or GP_VR_RIGHT, -1 when the controllers are not a mouse: in flight, or not in use
int gamepad_vr_pointer_hand(void)
{
	if (!m_gamepadVr || (gps.scene_id == Scene::FLIGHT) || (gps.scene_id == Scene::DEAD)) {
		return -1;
	}
	return vrp.hand;
}

void gamepad_device_added(const int device_index)
{
	if ((m_gameController == NULL) && (device_index == gpc.controller_id)) {
		gamepad_open(device_index);
	}
}

void gamepad_device_removed(const SDL_JoystickID instance_id)
{
	if (gamepad_is_used(instance_id)) {
		Logger->info("joystick (instance {}) disconnected", instance_id);
		gamepad_release_all();
		gamepad_close();
		m_gamepadVr = false;
	}
}

/// \brief release everything the joystick may be holding: flight axes, simulated keys and mouse buttons
void gamepad_release_all(void)
{
	EventDispatcher::I->DispatchEvent(EventType::E_JOYSTICK_AXIS, (int16_t)0, (int16_t)0);
	gps.dead_zone_announced = 1;

	SetPress(false, inputMapping.Forward);
	SetPress(false, inputMapping.Backwards);
	SetPress(false, inputMapping.Left);
	SetPress(false, inputMapping.Right);
	SetPress(false, inputMapping.SpellMenu);
	SetPress(false, inputMapping.Map);
	SetPress(false, SDL_SCANCODE_P);
	SetPress(false, SDL_SCANCODE_ESCAPE);
	SetPress(false, SDL_SCANCODE_SPACE);

	uint32_t release = 0;
	if (gps.mouse_buttons & 0x2) {
		release |= 0x4;
	}
	if (gps.mouse_buttons & 0x8) {
		release |= 0x10;
	}
	if (release) {
		MouseButtonEvents(release);
	}
	gps.mouse_buttons = 0;
	gps.last_trig_fire_R = 0;
	gps.last_trig_fire_L = 0;
}

bool gamepad_is_used(const SDL_JoystickID instance_id)
{
	return (m_gameController != NULL) && (instance_id == m_gameControllerInstanceId);
}

/// \brief initialize gamepad maximal coordinate values, default operating mode, etc
/// \param gameResWidth maximum x value
/// \param gameResHeight maximum y value
void gamepad_init(const int gameResWidth, const int gameResHeight)
{
	gps.max_x = gameResWidth;
	gps.max_y = gameResHeight;
	joystick_set_env(gps.max_x >> 1, gps.max_y >> 1);
	EventDispatcher::I->DispatchEvent(EventType::E_SCENE_CHANGE, Scene::PREAMBLE_MENU);
}

void AdjustStickCoords(vec2d_t* stick, std::vector<Maths::Zone>* zonesX, std::vector<Maths::Zone>* zonesY)
{
	// -32768 can not be negated as int16_t and would bypass the zones: use the same range on both sides
	if (stick->x < -INT16_MAX) {
		stick->x = -INT16_MAX;
	}
	if (stick->y < -INT16_MAX) {
		stick->y = -INT16_MAX;
	}

	if (stick->x >= 0)
	{
		stick->x = ((int16_t)Maths::CurveCoords(stick->x, stick->x, *zonesX));
	}
	else
	{
		stick->x = -((int16_t)Maths::CurveCoords(-stick->x, -stick->x, *zonesX));
	}

	if (stick->y >= 0)
	{
		stick->y = ((int16_t)Maths::CurveCoords(stick->y, stick->y, *zonesY));
	}
	else
	{
		stick->y = -((int16_t)Maths::CurveCoords(-stick->y, -stick->y, *zonesY));
	}
}

/// \brief flight support via conversion from stick coordinates to pointer coordinates
/// \param  stick input axis values
/// \param  point output simulated mouse pointer values
/// \return 0 if stick is in the dead zone or GP_FLIGHT_UPDATE otherwise
uint16_t gamepad_axis_flight_conv(vec2d_t *stick, pointer_sys_t *point)
{
	uint16_t ret = 0;
	AdjustStickCoords(stick, &gpc.axis_yaw_sensitivity, &gpc.axis_pitch_sensitivity);
	int16_t axis_yaw = stick->x;
	int16_t axis_pitch = stick->y;

	if ((axis_yaw < gpc.axis_yaw_dead_zone) && (axis_yaw > -gpc.axis_yaw_dead_zone)) {
		point->x = gps.rest_x;
	} else {
		// use two different linear interpolation equations since the
		// resting coordinate is not always the center of the display
		if (axis_yaw > 0) {
			point->x = (((gps.max_x - gps.rest_x) * axis_yaw) >> 15) + gps.rest_x;
		} else {
			point->x = ((gps.rest_x * axis_yaw) >> 15) + gps.rest_x;
		}
		ret = GP_FLIGHT_UPDATE;
	}

	if ((axis_pitch < gpc.axis_pitch_dead_zone) && (axis_pitch > -gpc.axis_pitch_dead_zone)) {
		point->y = gps.rest_y;
	} else {
		// use two different linear interpolation equations since the
		// resting coordinate is not always the center of the display
		if (axis_pitch > 0) {
			point->y = (((gps.max_y - gps.rest_y) * axis_pitch) >> 15) + gps.rest_y;
		} else {
			point->y = ((gps.rest_y * axis_pitch) >> 15) + gps.rest_y;
		}
		ret = GP_FLIGHT_UPDATE;
	}

	return ret;
}

uint16_t gamepad_axis_flight_event(vec2d_t *stick)
{
	uint16_t ret = 0;
	AdjustStickCoords(stick, &gpc.axis_yaw_sensitivity, &gpc.axis_pitch_sensitivity);
	int16_t axis_yaw = stick->x;
	int16_t axis_pitch = stick->y;

	if ((axis_yaw < gpc.axis_yaw_dead_zone) && (axis_yaw > -gpc.axis_yaw_dead_zone)) {
		axis_yaw = 0;
	} else {
		ret = GP_FLIGHT_UPDATE;
	}

	if ((axis_pitch < gpc.axis_pitch_dead_zone) && (axis_pitch > -gpc.axis_pitch_dead_zone)) {
		axis_pitch = 0;
	} else {
		ret = GP_FLIGHT_UPDATE;
	}

	if (ret) {
		gps.dead_zone_announced = 0;
	} else if (gps.dead_zone_announced) {
		// stick resting: announce the centred position once, then stay quiet
		return ret;
	} else {
		gps.dead_zone_announced = 1;
	}

	EventDispatcher::I->DispatchEvent(EventType::E_JOYSTICK_AXIS, axis_yaw, axis_pitch);
	return ret;
}

/// \brief menu navigation support via conversion from stick coordinates to pointer coordinates
/// \param  stick input axis values
/// \param  point output simulated mouse pointer values
/// \return 0 if stick is in the dead zone or GP_NAV_UPDATE otherwise
uint16_t gamepad_axis_nav_conv(const vec2d_t *stick, pointer_sys_t *point)
{
	uint16_t ret = 0;
	int16_t axis_nav_ns = stick->x;
	int16_t axis_nav_ew = stick->y;

	if ((axis_nav_ns < gpc.axis_long_nav_dead_zone) && (axis_nav_ns > -gpc.axis_long_nav_dead_zone)) {
		// point->x remains unchanged
	} else {
		point->y += JOY_NAV_INC * (axis_nav_ns >> 13);
		ret = GP_NAV_UPDATE;
	}

	if ((axis_nav_ew < gpc.axis_trans_nav_dead_zone) && (axis_nav_ew > -gpc.axis_trans_nav_dead_zone)) {
		// point->y remains unchanged
	} else {
		point->x += JOY_NAV_INC * (axis_nav_ew >> 13);
		ret = GP_NAV_UPDATE;
	}

	return ret;
}

/// \brief menu navigation support via conversion from hat coordinates to pointer coordinates
/// \param  hat input value
/// \param  point output simulated mouse pointer values
/// \return 0 if stick is resting or GP_NAV_UPDATE otherwise
uint16_t gamepad_hat_nav_conv(const vec1d_t *hat, pointer_sys_t *point)
{
	uint16_t ret = 0;
	int16_t inv = 1;

	// dir can be a bitwise OR of two adjacent directions
	// so don't use 'else if' or 'switch'.

	if (hat->x_conf & GAMEPAD_AXIS_INVERTED) {
		inv = -1;
	}

	if (hat->x & SDL_HAT_UP) {
		point->y += inv * JOY_NAV_INC * 2;
		ret = GP_NAV_UPDATE;
	}

	if (hat->x & SDL_HAT_DOWN) {
		point->y -= inv * JOY_NAV_INC * 2;
		ret = GP_NAV_UPDATE;
	}

	if (hat->x & SDL_HAT_RIGHT) {
		point->x += JOY_NAV_INC * 2;
		ret = GP_NAV_UPDATE;
	}

	if (hat->x & SDL_HAT_LEFT) {
		point->x -= JOY_NAV_INC * 2;
		ret = GP_NAV_UPDATE;
	}

	return ret;
}

#define GP_MOV_FWD    0x1 ///< movement wanted: forward
#define GP_MOV_BACK   0x2 ///< movement wanted: backwards
#define GP_MOV_LEFT   0x4 ///< movement wanted: strafe left
#define GP_MOV_RIGHT  0x8 ///< movement wanted: strafe right

/// \brief longitudinal and transversal hat movement
/// \param  hat input value
/// \return wanted movement, bitwise OR of GP_MOV_*
uint8_t gamepad_hat_mov_conv(const vec1d_t *hat)
{
	uint8_t mov = 0;

	if (hat->x & SDL_HAT_UP) {
		mov |= GP_MOV_FWD;
	}
	if (hat->x & SDL_HAT_DOWN) {
		mov |= GP_MOV_BACK;
	}
	if (hat->x & SDL_HAT_RIGHT) {
		mov |= GP_MOV_RIGHT;
	}
	if (hat->x & SDL_HAT_LEFT) {
		mov |= GP_MOV_LEFT;
	}

	return mov;
}

/// \brief longitudinal and transversal movement via axes
/// \param  stick input axis values
/// \return wanted movement, bitwise OR of GP_MOV_*
uint8_t gamepad_axis_mov_conv(vec2d_t *stick)
{
	uint8_t mov = 0;
	int16_t axis_long_inv = 1;
	int16_t axis_long = stick->x;
	int16_t axis_trans = stick->y;

	if (stick->x_conf & GAMEPAD_AXIS_INVERTED) {
		axis_long_inv = -1;
	}

	if ((axis_long >= gpc.axis_long_dead_zone) || (axis_long <= -gpc.axis_long_dead_zone)) {
		mov |= (axis_long * axis_long_inv > 0) ? GP_MOV_FWD : GP_MOV_BACK;
	}

	if ((axis_trans >= gpc.axis_trans_dead_zone) || (axis_trans <= -gpc.axis_trans_dead_zone)) {
		mov |= (axis_trans > 0) ? GP_MOV_RIGHT : GP_MOV_LEFT;
	}

	return mov;
}

/// \brief press and release the movement keys for the movement wanted by the hat and the axes together
/// \param  mov wanted movement, bitwise OR of GP_MOV_*
/// a control at rest must not release a key another control is holding, so the hat and the axes
/// are combined first. when nothing moves the keys are released only a few times, which leaves
/// the keyboard usable
void gamepad_apply_mov(const uint8_t mov)
{
	if (!mov) {
		if (gps.mov_key_announced < GP_MAX_KEY_RELEASE_ANN) {
			// player seems to always have some inertia, so this won't actually stop longitudinal movement
			SetPress(false, inputMapping.Forward);
			SetPress(false, inputMapping.Backwards);
			SetPress(false, inputMapping.Right);
			SetPress(false, inputMapping.Left);
			gps.mov_key_announced++;
		}
		return;
	}
	gps.mov_key_announced = 0;

	if (mov & GP_MOV_FWD) {
		SetPress(false, inputMapping.Backwards);
		SetPress(true, inputMapping.Forward);
	} else if (mov & GP_MOV_BACK) {
		SetPress(false, inputMapping.Forward);
		SetPress(true, inputMapping.Backwards);
	} else {
		SetPress(false, inputMapping.Forward);
		SetPress(false, inputMapping.Backwards);
	}

	if (mov & GP_MOV_RIGHT) {
		SetPress(false, inputMapping.Left);
		SetPress(true, inputMapping.Right);
	} else if (mov & GP_MOV_LEFT) {
		SetPress(false, inputMapping.Right);
		SetPress(true, inputMapping.Left);
	} else {
		SetPress(false, inputMapping.Right);
		SetPress(false, inputMapping.Left);
	}
}

/// \brief button-like action via conversion from axis coordinates to a boolean (for xbox trigger buttons)
/// \param  input axis value
/// \return 0 is button is inside the dead zone, 1 otherwise
void gamepad_axis_bool_conv(const int16_t input, bool *ret)
{
	if (input > -32767 + gpc.trigger_dead_zone) {
		*ret = 1;
	} else {
		*ret = 0;
	}
}

/// \brief the VR hand that moves the pointer: pulling the other hand's trigger gives it the pointer, in every menu.
///        that pull only takes the pointer, the next one clicks
/// \param pointing the controllers are a mouse now (outside flight). otherwise the triggers are only followed, so that
///        one still held when a menu opens is not a new pull
void gamepad_vr_hand_conv(const bool pointing)
{
	for (int i = 0; i < GP_VR_HANDS; i++) {
		bool trigger = false;
		gamepad_axis_bool_conv(vrp.hits[i].trigger, &trigger);
		if (!trigger || !pointing) {
			vrp.taking[i] = false;
		} else if (!vrp.trigger[i] && (i != vrp.hand) && vrp.hits[i].tracked) {
			vrp.hand = i;
			vrp.taking[i] = true;
			vrp.waiting = false;
		}
		vrp.trigger[i] = trigger;
	}
	// the hand's controller is off or out of sight: the other one, if it is there
	if (pointing && !vrp.hits[vrp.hand].tracked && vrp.hits[1 - vrp.hand].tracked) {
		vrp.hand = 1 - vrp.hand;
		vrp.waiting = false;
	}
}

/// \brief outside flight, the VR controller's aim as the mouse position
/// \param  moved_elsewhere the mouse, the stick or the game itself (a menu placing the pointer on a button) moved the pointer
/// \param  x output, in the game's mouse coordinates
/// \param  y output, in the game's mouse coordinates
/// \return true if the pointer goes to x, y
bool gamepad_vr_pointer_conv(const bool moved_elsewhere, int32_t *x, int32_t *y)
{
	const gamepad_vr_hit_t &hit = vrp.hits[vrp.hand];
	if (!hit.hit) {
		vrp.waiting = false;
		return false;
	}
	if (moved_elsewhere) {
		vrp.waiting = true;
		vrp.anchor_x = hit.x;
		vrp.anchor_y = hit.y;
	}
	if (vrp.waiting) {
		if ((SDL_fabsf(hit.x - vrp.anchor_x) < GP_VR_TAKE_OVER) && (SDL_fabsf(hit.y - vrp.anchor_y) < GP_VR_TAKE_OVER)) {
			return false;
		}
		vrp.waiting = false;
	}

	// the mouse area of UpdateMouseEventData_8CB3A, which stops the pointer 2 short of the right and bottom edges
	const int32_t width = DefaultResolutions() ? 640 : UiScreenWidth();
	const int32_t height = DefaultResolutions() ? 480 : UiScreenHeight();
	*x = (int32_t)(hit.x * (width - 2));
	*y = (int32_t)(hit.y * (height - 2));
	return true;
}

/// \brief emulate a mouse based on data provided by a gamepad or joystick
/// \param gpe  gamepad_event_t event structure populated thru SDL_PollEvent()
void gamepad_event_mgr(gamepad_event_t *gpe)
{
	uint16_t button_state = 0;
	uint8_t flight_mode = 1; // are we doing flight or menu navigation
	uint16_t conv_state = 0;
	pointer_sys_t flight;
	pointer_sys_t nav;
	vec2d stick;
	vec1d hat;
	bool trig_fire_R = 0, trig_fire_L = 0;
	// in flight the stick feeds E_JOYSTICK_AXIS and no mouse events are emulated
	const bool in_flight = (gps.scene_id == Scene::FLIGHT);

	// the real mouse has priority: when it moved, the joystick pointer continues from where the mouse is
	int mouse_x = 0;
	int mouse_y = 0;
	SDL_GetMouseState(&mouse_x, &mouse_y);
	const bool mouse_moved = (mouse_x != gps.mouse_x) || (mouse_y != gps.mouse_y);
	gps.mouse_x = mouse_x;
	gps.mouse_y = mouse_y;
	if (mouse_moved) {
		gps.x = mouse_x;
		gps.y = mouse_y;
	}

	// decide if we are handling flight mode or menu navigation mode
	// default mode, based on scene
	if (gps.nav_mode) {
		flight_mode = 0;
	}

	// overwrite scene-based mode based on what button is pressed
	if (SDL_JoystickGetButton(m_gameController, gpc.button_spell - 1)) {
		flight_mode = 0;
	}

	if (SDL_GetModState() & KMOD_CTRL) {
		flight_mode = 0;
	}

	stick.x = gpe->axis_yaw;
	stick.y = gpe->axis_pitch;
	flight.x = gps.x;
	flight.y = gps.y;
	// flight yaw/pitch is always done via two axes
	if (in_flight) {
		gamepad_axis_flight_event(&stick);
	} else if (!mouse_moved) {
		conv_state |= gamepad_axis_flight_conv(&stick, &flight);
	}

	if (!mouse_moved) {
		// menu navigation
		nav.x = gps.x;
		nav.y = gps.y;

		if (gpc.hat_nav_conf & GAMEPAD_ITEM_ENABLED) {
			// menu navigation is done via a hat control
			hat.x = gpe->hat_nav;
			hat.x_conf = gpc.hat_nav_conf;
			conv_state |= gamepad_hat_nav_conv(&hat, &nav);
		} else if (gpc.axis_nav_ns_conf & gpc.axis_nav_ew_conf & GAMEPAD_ITEM_ENABLED) {
			// menu navigation is done via two axes
			stick.x = gpe->axis_nav_ns;
			stick.y = gpe->axis_nav_ew;
			conv_state |= gamepad_axis_nav_conv(&stick, &nav);
		}

		if (flight_mode) {
			gps.x = flight.x;
			gps.y = flight.y;
		} else {
			gps.x = nav.x;
			gps.y = nav.y;
		}
	}

	if (gps.x < JOY_MIN_X) {
		gps.x = JOY_MIN_X;
	} else if (gps.x > gps.max_x) {
		gps.x = gps.max_x;
	}

	if (gps.y < JOY_MIN_Y) {
		gps.y = JOY_MIN_Y;
	} else if (gps.y > gps.max_y) {
		gps.y = gps.max_y;
	}

	// a VR controller pointing at the screen moves the pointer there
	int32_t vr_x = 0;
	int32_t vr_y = 0;
	bool vr_pointer = false;
	bool vr_pointing = false;
	gamepad_vr_hand_conv(gamepad_vr_pointer_hand() >= 0);
	const bool vr_taking = vrp.taking[GP_VR_LEFT] || vrp.taking[GP_VR_RIGHT];
	if (gamepad_vr_pointer_hand() >= 0) {
		vr_pointer = gamepad_vr_pointer_conv(mouse_moved || (conv_state & GP_NAV_UPDATE), &vr_x, &vr_y);
		vr_pointing = vrp.hits[vrp.hand].hit;
	}
	if (vr_pointer) {
		// the stick continues from there
		int16_t window_x = (int16_t)vr_x;
		int16_t window_y = (int16_t)vr_y;
		ScaleDownMouseCoordsToVga(window_x, window_y);
		gps.x = window_x;
		gps.y = window_y;
	}

	// longitudinal/transversal movement 
	// (aka forward/back/strafe right/strafe left)
	// the hat and the axes can both be enabled: combine them before touching the keys
	bool mov_enabled = false;
	uint8_t mov = 0;
	if (gpc.hat_mov_conf & GAMEPAD_ITEM_ENABLED) {
		// if movement is done via a hat
		hat.x = gpe->hat_mov;
		hat.x_conf = gpc.hat_mov_conf;
		mov |= gamepad_hat_mov_conv(&hat);
		mov_enabled = true;
	}

	if (((gpc.axis_long_conf & GAMEPAD_ITEM_ENABLED) || (gpc.axis_trans_conf & GAMEPAD_ITEM_ENABLED)) && (gps.scene_id != Scene::SPELL_MENU)) {
		// if movement is done via two axes
		stick.x = gpe->axis_long;
		stick.x_conf = gpc.axis_long_conf;
		stick.y = gpe->axis_trans;
		mov |= gamepad_axis_mov_conv(&stick);
		mov_enabled = true;
	}

	if (mov_enabled) {
		gamepad_apply_mov(mov);
	}

	// trigger commands
	if (gpc.axis_fire_R_conf & GAMEPAD_ITEM_ENABLED) {
		gamepad_axis_bool_conv(gpe->axis_fire_R, &trig_fire_R);
		if (trig_fire_R != gps.last_trig_fire_R) {
			if (trig_fire_R) {
				// pointing at a menu, either trigger is a click: the menus only take the left button.
				// the spell menu has a use for both: they give the spell to the left or the right hand
				gps.trig_fire_R_button = (vr_pointing && (gps.scene_id != Scene::SPELL_MENU)) ? 0x2 : 0x8;
				if (vr_taking) {
					gps.trig_fire_R_button = 0;
				}
				button_state |= gps.trig_fire_R_button;
			} else {
				// the release of 0x2 is 0x4, of 0x8 0x10
				button_state |= gps.trig_fire_R_button << 1;
			}
			gps.last_trig_fire_R = trig_fire_R;
		}
	}

	if (gpc.axis_fire_L_conf & GAMEPAD_ITEM_ENABLED) {
		gamepad_axis_bool_conv(gpe->axis_fire_L, &trig_fire_L);
		if (trig_fire_L != gps.last_trig_fire_L) {
			if (trig_fire_L) {
				gps.trig_fire_L_button = vr_taking ? 0 : 0x2;
				button_state |= gps.trig_fire_L_button;
			} else {
				button_state |= gps.trig_fire_L_button << 1;
			}
			gps.last_trig_fire_L = trig_fire_L;
		}
	}

	// temporary place for testing haptic effects
	if (gpe->btn_pressed) {
		if (gpe->btn_pressed & GP_BTN(gpc.button_fire_R)) {
			button_state |= 0x8;
		}
		if (gpe->btn_pressed & GP_BTN(gpc.button_fire_L)) {
			button_state |= 0x2;
			//haptic_rumble_triggers_effect(0, 32000, 1000);
		}
		if (gps.scene_id != Scene::FLIGHT && (gpe->btn_pressed & GP_BTN(gpc.button_menu_select))) {
			button_state |= 0x2;
		}
		if (gps.scene_id != Scene::FLIGHT_MENU && (gpe->btn_pressed & GP_BTN(gpc.button_spell))) {
			SetPress(true, inputMapping.SpellMenu);
			//haptic_rumble_triggers_effect(32000, 0, 1000);
		}
		if (gpe->btn_pressed & GP_BTN(gpc.button_minimap)) {
			SetPress(true, inputMapping.Map);
			//haptic_run_effect(hs.quake);
			//haptic_rumble_effect(0.5, 2000);
		}
		if (gpe->btn_pressed & GP_BTN(gpc.button_pause_menu)) {
			SetPress(true, SDL_SCANCODE_P);
		}
		if (gpe->btn_pressed & GP_BTN(gpc.button_fwd)) {
			SetPress(true, inputMapping.Forward);
		}
		if (gpe->btn_pressed & GP_BTN(gpc.button_back)) {
			SetPress(true, inputMapping.Backwards);
		}
		if (gpe->btn_pressed & GP_BTN(gpc.button_esc)) {
			SetPress(true, SDL_SCANCODE_ESCAPE);
		}
		if (gps.scene_id == Scene::DEAD) {
			SetPress(true, SDL_SCANCODE_SPACE);
		}
	}

	if (gpe->btn_released) {
		if (gpe->btn_released & GP_BTN(gpc.button_fire_R)) {
			button_state |= 0x10;
		}
		if (gpe->btn_released & GP_BTN(gpc.button_fire_L)) {
			button_state |= 0x4;
		}
		if (gps.scene_id != Scene::FLIGHT && (gpe->btn_released & GP_BTN(gpc.button_menu_select))) {
			button_state |= 0x4;
		}
		if (gps.scene_id != Scene::FLIGHT_MENU && (gpe->btn_released & GP_BTN(gpc.button_spell))) {
			SetPress(false, inputMapping.SpellMenu);
		}
		if (gpe->btn_released & GP_BTN(gpc.button_minimap)) {
			SetPress(false, inputMapping.Map);
		}
		if (gpe->btn_released & GP_BTN(gpc.button_pause_menu)) {
			SetPress(false, SDL_SCANCODE_P);
		}
		if (gpe->btn_released & GP_BTN(gpc.button_fwd)) {
			SetPress(false, inputMapping.Forward);
		}
		if (gpe->btn_released & GP_BTN(gpc.button_back)) {
			SetPress(false, inputMapping.Backwards);
		}
		if (gpe->btn_released & GP_BTN(gpc.button_esc)) {
			SetPress(false, SDL_SCANCODE_ESCAPE);
		}
		if (gps.scene_id == Scene::DEAD) {
			SetPress(false, SDL_SCANCODE_SPACE);
		}
	}

	if (gpe->btn_pressed || gpe->btn_released) {
		Logger->trace("joy pressed {}  released {}  mouse {}", gpe->btn_pressed, gpe->btn_released, button_state);
	}

	// mouse buttons held by the joystick, released if it gets disconnected
	if (button_state & 0x2) {
		gps.mouse_buttons |= 0x2;
	}
	if (button_state & 0x4) {
		gps.mouse_buttons &= ~0x2;
	}
	if (button_state & 0x8) {
		gps.mouse_buttons |= 0x8;
	}
	if (button_state & 0x10) {
		gps.mouse_buttons &= ~0x8;
	}

	if (in_flight) {
		// no pointer emulation in flight, axis data was already sent via E_JOYSTICK_AXIS.
		// buttons and triggers still fire, at the current pointer position so roll and pitch are unaffected
		if (button_state) {
			MouseButtonEvents(button_state & 0x7f);
		}
		return;
	}

	if (vr_pointer) {
		// straight to the game's coordinates, 0x1: the position changed
		MouseEvents((button_state & 0x7f) | 0x1, vr_x, vr_y);
		return;
	}

	if (button_state) {
		goto announce;
	}

	if (!conv_state) {
		// joystick resting: leave the pointer to the mouse
		return;
	}

announce:

	SetMouseEvents(button_state & 0x7f, gps.x, gps.y);

	//Logger->info("gpc.axis_dead_zone not big enough fly ({},{}) nav ({},{}) conv_state {}", ge->axis_yaw, ge->axis_pitch, ge->axis_nav_ns, ge->axis_nav_ew, conv_state);
}

/// \brief once per frame read out all axes and hats, for perfect smoothness
/// \param gpe event data
void gamepad_poll_data(gamepad_event_t *gpe)
{

	if (!gps.initialized) {
		return;
	}

	// make sure to poll for the axis data on every single frame
	// otherwise we get janky movement since there is no event
	// if the joystick is held still outside the rest position

	if (gpc.axis_yaw_conf & GAMEPAD_ITEM_ENABLED) {
		gpe->axis_yaw = SDL_JoystickGetAxis(m_gameController, gpc.axis_yaw);
	}

	if (gpc.axis_pitch_conf & GAMEPAD_ITEM_ENABLED)  {
		gpe->axis_pitch = SDL_JoystickGetAxis(m_gameController, gpc.axis_pitch);
	}

	if (gpc.axis_long_conf & GAMEPAD_ITEM_ENABLED) {
		gpe->axis_long = SDL_JoystickGetAxis(m_gameController, gpc.axis_long);
	}

	if (gpc.axis_trans_conf & GAMEPAD_ITEM_ENABLED) {
		gpe->axis_trans = SDL_JoystickGetAxis(m_gameController, gpc.axis_trans);
	}

	if (gpc.axis_nav_ns_conf & GAMEPAD_ITEM_ENABLED) {
		gpe->axis_nav_ns = SDL_JoystickGetAxis(m_gameController, gpc.axis_nav_ns);
	}

	if (gpc.axis_nav_ew_conf & GAMEPAD_ITEM_ENABLED) {
		gpe->axis_nav_ew = SDL_JoystickGetAxis(m_gameController, gpc.axis_nav_ew);
	}

	if (gpc.hat_nav_conf & GAMEPAD_ITEM_ENABLED) {
		gpe->hat_nav = SDL_JoystickGetHat(m_gameController, gpc.hat_nav);
	}

	if (gpc.hat_mov_conf & GAMEPAD_ITEM_ENABLED) {
		gpe->hat_mov = SDL_JoystickGetHat(m_gameController, gpc.hat_mov);
	}

	if (gpc.axis_fire_R_conf & GAMEPAD_ITEM_ENABLED) {
		gpe->axis_fire_R = SDL_JoystickGetAxis(m_gameController, gpc.axis_fire_R);
	}

	if (gpc.axis_fire_L_conf & GAMEPAD_ITEM_ENABLED) {
		gpe->axis_fire_L = SDL_JoystickGetAxis(m_gameController, gpc.axis_fire_L);
	}

	// call the event handler only once per frame not inside the SDL_PollEvent() loop
	// https://stackoverflow.com/questions/39376356/non-instantaneous-jerky-movement-using-sdl2-opengl
	gamepad_event_mgr(gpe);
}

/// \brief reconfigure gamepad maximum coverage and operating mode based on recode scene
/// \param scene_id one of SCENE_PREAMBLE_MENU, SCENE_FLIGHT, SCENE_FLIGHT_MENU
void set_scene(const Scene scene_id)
{
	int16_t maxX = 640;
	int16_t maxY = 480;

	if (gps.scene_id != scene_id) {
		gps.dead_zone_announced = 0;
	}
	gps.scene_id = scene_id;
	switch (scene_id) {
		case Scene::PREAMBLE_MENU:
			gps.max_x = 640;
			gps.max_y = 480;
			gps.nav_mode = 1;
			break;
		case Scene::FLIGHT:
			gps.rest_x = (maxX * mouseScaleX) / 2;
			gps.rest_y = (maxY * mouseScaleY) / 2;
			gps.max_x = maxX * mouseScaleX;
			gps.max_y = maxY * mouseScaleY;
			gps.nav_mode = 0;
			break;
		case Scene::FLIGHT_MENU:
		case Scene::CHAT_MENU:
		case Scene::SPELL_MENU:
			gps.max_x = screenWidth_18062C;
			gps.max_y = screenHeight_180624;
			gps.nav_mode = 1;
			break;
		default:
			gps.max_x = screenWidth_18062C;
			gps.max_y = screenHeight_180624;
			break;
	}
	Logger->trace("set scene {}, nav_mode {}", (int)scene_id, gps.nav_mode);
}

void OnResolutionChanged(uint32_t width, uint32_t height)
{
	int16_t maxX = 640;
	int16_t maxY = 480;

	if (gps.scene_id == Scene::FLIGHT)
	{
		gps.rest_x = (maxX * mouseScaleX) / 2;
		gps.rest_y = (maxY * mouseScaleY) / 2;
		gps.max_x = maxX * mouseScaleX;
		gps.max_y = maxY * mouseScaleY;
	}
}

/// \brief set the x,y simulated mouse pointer coordinates of the joystick rest position
/// \param x coordinate
/// \param y coordinate
void joystick_set_env(const int32_t x, const int32_t y)
{
	Logger->trace("pointer rest at {},{} scene {}, window size {},{}", x, y, (int)gps.scene_id, gps.max_x, gps.max_y);
	if (gps.scene_id != Scene::FLIGHT)
	{
		gps.rest_x = x;
		gps.rest_y = y;
	}
	gps.x = x;
	gps.y = y;
}

/// \brief unfinished load effects to be sent to the haptic subsystem
/// \return EXIT_FAILURE on error, EXIT_SUCCESS otherwise
int8_t haptic_load_effects(void) {
	SDL_HapticEffect effect;
	int16_t max_effects = 0;

	if ((hs.cap & SDL_HAPTIC_SINE)==0) {
		Logger->info("haptic sine not supported");
		return EXIT_FAILURE;
	}

	max_effects = SDL_HapticNumEffects(m_haptic);
	if (max_effects < 0) {
		Logger->info("SDL_HapticNumEffects() error {}", SDL_GetError());
	}

	// quake effect
	SDL_memset( &effect, 0, sizeof(SDL_HapticEffect) ); // 0 is safe default
	effect.type = SDL_HAPTIC_SINE;
	effect.periodic.direction.type = SDL_HAPTIC_POLAR; // polar coordinates
	effect.periodic.direction.dir[0] = 18000; // force comes from south
	effect.periodic.period = 1000; // time in ms
	effect.periodic.magnitude = 10000; // out of 32767 strength
	effect.periodic.length = 3000; // time in ms
	effect.periodic.attack_length = 1000; // takes 1 second to get max strength
	effect.periodic.fade_length = 1000; // takes 1 second to fade away

	hs.quake = SDL_HapticNewEffect(m_haptic, &effect);

	return EXIT_SUCCESS;
}

/// \brief send sine-based effect to the haptic subsystem
/// \param effect_id  identifier
void haptic_run_effect(const int effect_id) {
	if (!hs.enabled || ((hs.cap & SDL_HAPTIC_SINE)==0)) {
		return;
	}
	Logger->info("run_effect {}", effect_id);
	SDL_HapticRunEffect(m_haptic, effect_id, 1);
}

/// \brief send rumble effect to the haptic subsystem
/// \param strength defined in the [0-1.0] interval
/// \param length  effect duration in ms
void haptic_rumble_effect(const float strength, const uint32_t length) {
	if ((!hs.enabled) || (!hs.rumble)) {
		return;
	}
	Logger->info("run_rumble {},{}", strength, length);
	SDL_HapticRumblePlay(m_haptic, strength, length);
}

/// \brief send rumble effect to the trigger buttons
/// \param strength_l TL effect level
/// \param strength_r TR effect level
/// \param length effect duration in ms
void haptic_rumble_triggers_effect(const uint16_t strength_l, const uint16_t strength_r, const uint32_t length) {
	if ((!hs.enabled) || (!hs.rumble_trig)) {
		return;
	}
#ifdef _MSC_VER
	//SDL_JoystickRumbleTriggers(m_gameController, strength_l, strength_r, length);
#endif
}

