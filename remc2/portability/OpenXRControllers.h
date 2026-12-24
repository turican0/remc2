#pragma once
#ifndef OPENXRCONTROLLERS_H
#define OPENXRCONTROLLERS_H

#include <SDL2/SDL.h>
#include <openxr/openxr.h>

// A VR headset's hand controllers, read through OpenXR actions and given to the game as a joystick.
//
// The thumbsticks, triggers and buttons are OpenXR actions (bound for the Touch, Index, Windows Mixed Reality, Vive
// and the simple controller). Once a frame (OpenXRRenderer::OnBeginFrame) they are synced and written into a virtual
// SDL joystick laid out as SDL shows an Xbox pad, so port_sdl_joystick.cpp reads them as it reads any gamepad, with
// the active gamePad bindings of config.json (its "XBox Controller" works as it is; README_controllers):
//   axes    1 left stick x, 2 left stick y (up -), 3 right stick x, 4 right stick y (up -), 5 left trigger,
//           6 right trigger (released -32768)
//   buttons 1 A, 2 B, 3 X, 4 Y, 5 left grip, 6 right grip, 7 (none), 8 menu, 9 left stick click, 10 right stick click
//
// The virtual joystick is there only while the session has a controller (the runtime says which with an interaction
// profile): it is then used in place of the configured gamepad, which comes back when the controllers go.
//
// Where each hand points (its aim pose) is there too, for the renderer: outside flight it moves the game's mouse
// (OpenXRRenderer::UpdatePointer, gamepad_vr_pointer).
class OpenXRControllers
{
public:
	enum Hand { LeftHand, RightHand, HandCount };

	// The actions and their bindings: after the instance, before the session
	bool Create(XrInstance instance);
	// The actions are used by this session (once, after it was created)
	bool AttachSession(XrSession session);
	// The runtime picked (or dropped) the controllers' interaction profile: the joystick comes or goes
	void OnInteractionProfileChanged();
	// Once a frame: reads the controllers (focused: the session has the input, otherwise all released)
	void Update(bool focused);
	// Where the hand points at that time, in baseSpace: from the pose's position along its -z. False: not tracked now
	bool LocateAim(Hand hand, XrSpace baseSpace, XrTime time, XrPosef& pose) const;
	// The hand's trigger as the joystick has it: -32768 released, 32767 pulled
	Sint16 GetTrigger(Hand hand) const { return m_triggerValues[hand]; }
	// The session goes: the joystick goes with it
	void DetachSession();
	void Destroy();

private:
	enum Stick { LeftStick, RightStick, StickCount };
	enum Trigger { LeftTrigger, RightTrigger, TriggerCount };
	// in the joystick's button order (button 7, Xbox back, has no action)
	enum Button { ButtonA, ButtonB, ButtonX, ButtonY, LeftGrip, RightGrip, Menu, LeftStickClick, RightStickClick, ButtonCount };

	XrPath Path(const char* path) const;
	bool CreateAction(XrAction& action, XrActionType type, const char* name, const char* localizedName);
	void SuggestBindings();
	bool HasController() const;
	void AttachJoystick();
	void DetachJoystick();
	void WriteJoystick(bool focused);

	XrInstance m_instance = XR_NULL_HANDLE;
	XrSession m_session = XR_NULL_HANDLE;
	XrActionSet m_actionSet = XR_NULL_HANDLE;
	XrAction m_sticks[StickCount] = { XR_NULL_HANDLE, XR_NULL_HANDLE };
	XrAction m_triggers[TriggerCount] = { XR_NULL_HANDLE, XR_NULL_HANDLE };
	XrAction m_buttons[ButtonCount] = {};
	XrAction m_aims[HandCount] = { XR_NULL_HANDLE, XR_NULL_HANDLE };
	XrSpace m_aimSpaces[HandCount] = { XR_NULL_HANDLE, XR_NULL_HANDLE };   // the session's
	bool m_focused = false;                                // the last Update read the controllers
	Sint16 m_triggerValues[TriggerCount] = { SDL_JOYSTICK_AXIS_MIN, SDL_JOYSTICK_AXIS_MIN };

	SDL_Joystick* m_joystick = nullptr;   // the virtual joystick (this side's handle, which sets its values)
	SDL_JoystickID m_joystickId = -1;
};

#endif //OPENXRCONTROLLERS_H
