#pragma once
#ifndef PORT_SDL_JOYSTICK_H
#define PORT_SDL_JOYSTICK_H

#include "../engine/Scene.h"
#include "../engine/globals.h"

///< gamepad_event_t flags
#define      GP_BTN_RELEASED  0x40
#define       GP_BTN_PRESSED  0x80

#define            GP_BTN_MAX  63
#define           GP_BTN(btn)  ((((uint32_t)(btn)) <= GP_BTN_MAX) ? (1ULL << (btn)) : 0ULL)

struct gamepad_event {
	int16_t axis_yaw;
	int16_t axis_pitch;
	int16_t axis_long;
	int16_t axis_trans;
	int16_t axis_nav_ns;
	int16_t axis_nav_ew;
	int16_t axis_fire_R;
	int16_t axis_fire_L;
	uint8_t hat_nav;
	uint8_t hat_mov;
	uint64_t btn_released;  ///< bitwise OR of every released button
	uint64_t btn_pressed;   ///< bitwise OR of every pressed button
	uint8_t flag;           ///< bitwise OR of every parameter that was updated
};
typedef struct gamepad_event gamepad_event_t;

#define            GP_VR_LEFT  0
#define           GP_VR_RIGHT  1
#define           GP_VR_HANDS  2

///< where a VR controller points on the game's screen (the menu screen or the HUD's panel in the headset)
struct gamepad_vr_hit {
	bool tracked;           ///< the headset knows where the controller is
	bool hit;               ///< it points at the screen
	float x;                ///< 0 left edge .. 1 right edge
	float y;                ///< 0 top edge .. 1 bottom edge
	int16_t trigger;        ///< its trigger as a joystick axis, -32768 released
};
typedef struct gamepad_vr_hit gamepad_vr_hit_t;

void set_scene(const Scene scene_id);
void joystick_set_env(const int32_t x, const int32_t y);
void gamepad_sdl_init(void);
void gamepad_sdl_close(void);
void gamepad_open(const int device_index);
void gamepad_close(void);
void gamepad_device_added(const int device_index);
void gamepad_device_removed(const int32_t instance_id);
void gamepad_release_all(void);
bool gamepad_is_used(const int32_t instance_id);
void gamepad_vr_attach(const int device_index);
void gamepad_vr_detach(void);
void gamepad_vr_pointer(const gamepad_vr_hit_t *hits);
int gamepad_vr_pointer_hand(void);
void gamepad_init(const int gameResWidth, const int gameResHeight);
void gamepad_poll_data(gamepad_event_t *gpe);
void OnResolutionChanged(uint32_t width, uint32_t height);

void haptic_open(void);
int8_t haptic_load_effects(void);
void haptic_run_effect(const int effect_id);
void haptic_rumble_effect(const float strength, const uint32_t length);
void haptic_rumble_triggers_effect(const uint16_t strength_l, const uint16_t strength_r, const uint32_t length);

#endif //PORT_SDL_JOYSTICK
