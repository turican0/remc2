#include "OpenXRControllers.h"
#include "port_filesystem.h"
#include "port_sdl_joystick.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace
{
	constexpr int kAxisCount = 6;
	constexpr int kButtonCount = 10;
	// the joystick's axes for the sticks (x, y) and the triggers: as SDL shows an Xbox pad
	constexpr int kStickAxes[2][2] = { { 0, 1 }, { 2, 3 } };
	constexpr int kTriggerAxes[2] = { 4, 5 };
	// the joystick's button for each OpenXRControllers::Button (7, Xbox back, has none)
	constexpr int kButtonIndex[] = { 0, 1, 2, 3, 4, 5, 7, 8, 9 };

	// a stick's -1..1 as a joystick axis
	Sint16 StickAxis(float value)
	{
		return static_cast<Sint16>(std::lround(std::clamp(value, -1.0f, 1.0f) * 32767.0f));
	}

	// a trigger's 0..1 as a joystick axis: -32768 released, 32767 pulled (as the Xbox pad's triggers)
	Sint16 TriggerAxis(float value)
	{
		return static_cast<Sint16>(std::lround(-32768.0f + std::clamp(value, 0.0f, 1.0f) * 65535.0f));
	}
}

XrPath OpenXRControllers::Path(const char* path) const
{
	XrPath xrPath = XR_NULL_PATH;
	if (XR_FAILED(xrStringToPath(m_instance, path, &xrPath)))
		return XR_NULL_PATH;
	return xrPath;
}

bool OpenXRControllers::CreateAction(XrAction& action, XrActionType type, const char* name, const char* localizedName)
{
	XrActionCreateInfo actionInfo{ XR_TYPE_ACTION_CREATE_INFO };
	actionInfo.actionType = type;
	strncpy(actionInfo.actionName, name, XR_MAX_ACTION_NAME_SIZE - 1);
	strncpy(actionInfo.localizedActionName, localizedName, XR_MAX_LOCALIZED_ACTION_NAME_SIZE - 1);
	if (XR_FAILED(xrCreateAction(m_actionSet, &actionInfo, &action)))
	{
		action = XR_NULL_HANDLE;
		return false;
	}
	return true;
}

// ── Set up ───────────────────────────────────────────────────────────────────────────────────────────────────
bool OpenXRControllers::Create(XrInstance instance)
{
	m_instance = instance;

	XrActionSetCreateInfo setInfo{ XR_TYPE_ACTION_SET_CREATE_INFO };
	strncpy(setInfo.actionSetName, "gameplay", XR_MAX_ACTION_SET_NAME_SIZE - 1);
	strncpy(setInfo.localizedActionSetName, "Gameplay", XR_MAX_LOCALIZED_ACTION_SET_NAME_SIZE - 1);
	if (XR_FAILED(xrCreateActionSet(m_instance, &setInfo, &m_actionSet)))
	{
		m_actionSet = XR_NULL_HANDLE;
		return false;
	}

	const bool created =
		CreateAction(m_sticks[LeftStick], XR_ACTION_TYPE_VECTOR2F_INPUT, "left_stick", "Left stick") &&
		CreateAction(m_sticks[RightStick], XR_ACTION_TYPE_VECTOR2F_INPUT, "right_stick", "Right stick") &&
		CreateAction(m_triggers[LeftTrigger], XR_ACTION_TYPE_FLOAT_INPUT, "left_trigger", "Left trigger") &&
		CreateAction(m_triggers[RightTrigger], XR_ACTION_TYPE_FLOAT_INPUT, "right_trigger", "Right trigger") &&
		CreateAction(m_buttons[ButtonA], XR_ACTION_TYPE_BOOLEAN_INPUT, "button_a", "Button A") &&
		CreateAction(m_buttons[ButtonB], XR_ACTION_TYPE_BOOLEAN_INPUT, "button_b", "Button B") &&
		CreateAction(m_buttons[ButtonX], XR_ACTION_TYPE_BOOLEAN_INPUT, "button_x", "Button X") &&
		CreateAction(m_buttons[ButtonY], XR_ACTION_TYPE_BOOLEAN_INPUT, "button_y", "Button Y") &&
		CreateAction(m_buttons[LeftGrip], XR_ACTION_TYPE_BOOLEAN_INPUT, "left_grip", "Left grip") &&
		CreateAction(m_buttons[RightGrip], XR_ACTION_TYPE_BOOLEAN_INPUT, "right_grip", "Right grip") &&
		CreateAction(m_buttons[Menu], XR_ACTION_TYPE_BOOLEAN_INPUT, "menu", "Menu") &&
		CreateAction(m_buttons[LeftStickClick], XR_ACTION_TYPE_BOOLEAN_INPUT, "left_stick_click", "Left stick click") &&
		CreateAction(m_buttons[RightStickClick], XR_ACTION_TYPE_BOOLEAN_INPUT, "right_stick_click", "Right stick click") &&
		CreateAction(m_aims[LeftHand], XR_ACTION_TYPE_POSE_INPUT, "left_aim", "Left aim") &&
		CreateAction(m_aims[RightHand], XR_ACTION_TYPE_POSE_INPUT, "right_aim", "Right aim");
	if (!created)
	{
		Destroy();
		return false;
	}

	SuggestBindings();
	return true;
}

// The bindings, one list per controller: the runtime uses the list of the controller in the player's hands. A list
// the runtime does not know is left out (the others still count)
void OpenXRControllers::SuggestBindings()
{
	struct Binding
	{
		XrAction action;
		const char* path;
	};
	struct Profile
	{
		const char* path;
		std::vector<Binding> bindings;
	};

	const Profile profiles[] = {
		{ "/interaction_profiles/oculus/touch_controller", {
			{ m_sticks[LeftStick], "/user/hand/left/input/thumbstick" },
			{ m_sticks[RightStick], "/user/hand/right/input/thumbstick" },
			{ m_triggers[LeftTrigger], "/user/hand/left/input/trigger/value" },
			{ m_triggers[RightTrigger], "/user/hand/right/input/trigger/value" },
			{ m_buttons[ButtonA], "/user/hand/right/input/a/click" },
			{ m_buttons[ButtonB], "/user/hand/right/input/b/click" },
			{ m_buttons[ButtonX], "/user/hand/left/input/x/click" },
			{ m_buttons[ButtonY], "/user/hand/left/input/y/click" },
			{ m_buttons[LeftGrip], "/user/hand/left/input/squeeze/value" },
			{ m_buttons[RightGrip], "/user/hand/right/input/squeeze/value" },
			{ m_buttons[Menu], "/user/hand/left/input/menu/click" },
			{ m_buttons[LeftStickClick], "/user/hand/left/input/thumbstick/click" },
			{ m_buttons[RightStickClick], "/user/hand/right/input/thumbstick/click" } } },
		// the left controller's A and B are the X and Y; no menu (its system button is the runtime's)
		{ "/interaction_profiles/valve/index_controller", {
			{ m_sticks[LeftStick], "/user/hand/left/input/thumbstick" },
			{ m_sticks[RightStick], "/user/hand/right/input/thumbstick" },
			{ m_triggers[LeftTrigger], "/user/hand/left/input/trigger/value" },
			{ m_triggers[RightTrigger], "/user/hand/right/input/trigger/value" },
			{ m_buttons[ButtonA], "/user/hand/right/input/a/click" },
			{ m_buttons[ButtonB], "/user/hand/right/input/b/click" },
			{ m_buttons[ButtonX], "/user/hand/left/input/a/click" },
			{ m_buttons[ButtonY], "/user/hand/left/input/b/click" },
			{ m_buttons[LeftGrip], "/user/hand/left/input/squeeze/value" },
			{ m_buttons[RightGrip], "/user/hand/right/input/squeeze/value" },
			{ m_buttons[LeftStickClick], "/user/hand/left/input/thumbstick/click" },
			{ m_buttons[RightStickClick], "/user/hand/right/input/thumbstick/click" } } },
		// the touchpads' clicks are A (right) and X (left)
		{ "/interaction_profiles/microsoft/motion_controller", {
			{ m_sticks[LeftStick], "/user/hand/left/input/thumbstick" },
			{ m_sticks[RightStick], "/user/hand/right/input/thumbstick" },
			{ m_triggers[LeftTrigger], "/user/hand/left/input/trigger/value" },
			{ m_triggers[RightTrigger], "/user/hand/right/input/trigger/value" },
			{ m_buttons[ButtonA], "/user/hand/right/input/trackpad/click" },
			{ m_buttons[ButtonX], "/user/hand/left/input/trackpad/click" },
			{ m_buttons[LeftGrip], "/user/hand/left/input/squeeze/click" },
			{ m_buttons[RightGrip], "/user/hand/right/input/squeeze/click" },
			{ m_buttons[Menu], "/user/hand/left/input/menu/click" },
			{ m_buttons[LeftStickClick], "/user/hand/left/input/thumbstick/click" },
			{ m_buttons[RightStickClick], "/user/hand/right/input/thumbstick/click" } } },
		// the trackpads are the sticks, their clicks the stick clicks
		{ "/interaction_profiles/htc/vive_controller", {
			{ m_sticks[LeftStick], "/user/hand/left/input/trackpad" },
			{ m_sticks[RightStick], "/user/hand/right/input/trackpad" },
			{ m_triggers[LeftTrigger], "/user/hand/left/input/trigger/value" },
			{ m_triggers[RightTrigger], "/user/hand/right/input/trigger/value" },
			{ m_buttons[LeftGrip], "/user/hand/left/input/squeeze/click" },
			{ m_buttons[RightGrip], "/user/hand/right/input/squeeze/click" },
			{ m_buttons[Menu], "/user/hand/left/input/menu/click" },
			{ m_buttons[LeftStickClick], "/user/hand/left/input/trackpad/click" },
			{ m_buttons[RightStickClick], "/user/hand/right/input/trackpad/click" } } },
		// only select (the triggers, pulled or not) and menu
		{ "/interaction_profiles/khr/simple_controller", {
			{ m_triggers[LeftTrigger], "/user/hand/left/input/select/click" },
			{ m_triggers[RightTrigger], "/user/hand/right/input/select/click" },
			{ m_buttons[Menu], "/user/hand/left/input/menu/click" } } },
	};

	for (const Profile& profile : profiles)
	{
		std::vector<XrActionSuggestedBinding> suggested;
		for (const Binding& binding : profile.bindings)
			suggested.push_back({ binding.action, Path(binding.path) });
		// every controller has its aim
		suggested.push_back({ m_aims[LeftHand], Path("/user/hand/left/input/aim/pose") });
		suggested.push_back({ m_aims[RightHand], Path("/user/hand/right/input/aim/pose") });
		XrInteractionProfileSuggestedBinding suggestion{ XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING };
		suggestion.interactionProfile = Path(profile.path);
		suggestion.countSuggestedBindings = static_cast<uint32_t>(suggested.size());
		suggestion.suggestedBindings = suggested.data();
		if (XR_FAILED(xrSuggestInteractionProfileBindings(m_instance, &suggestion)))
			Logger->debug("OpenXR: the runtime takes no bindings for {}", profile.path);
	}
}

bool OpenXRControllers::AttachSession(XrSession session)
{
	if (m_actionSet == XR_NULL_HANDLE)
		return false;
	XrSessionActionSetsAttachInfo attachInfo{ XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO };
	attachInfo.countActionSets = 1;
	attachInfo.actionSets = &m_actionSet;
	if (XR_FAILED(xrAttachSessionActionSets(session, &attachInfo)))
		return false;
	m_session = session;
	for (int i = 0; i < HandCount; i++)
	{
		XrActionSpaceCreateInfo spaceInfo{ XR_TYPE_ACTION_SPACE_CREATE_INFO };
		spaceInfo.action = m_aims[i];
		spaceInfo.poseInActionSpace.orientation.w = 1.0f;
		if (XR_FAILED(xrCreateActionSpace(m_session, &spaceInfo, &m_aimSpaces[i])))
		{
			m_aimSpaces[i] = XR_NULL_HANDLE;   // the hand does not move the mouse, the rest works
			Logger->warn("OpenXR: the {} controller can not point", i == LeftHand ? "left" : "right");
		}
	}
	return true;
}

// ── Controllers come and go ──────────────────────────────────────────────────────────────────────────────────
bool OpenXRControllers::HasController() const
{
	bool found = false;
	for (const char* hand : { "/user/hand/left", "/user/hand/right" })
	{
		XrInteractionProfileState state{ XR_TYPE_INTERACTION_PROFILE_STATE };
		if (XR_FAILED(xrGetCurrentInteractionProfile(m_session, Path(hand), &state)) || state.interactionProfile == XR_NULL_PATH)
			continue;
		char profile[XR_MAX_PATH_LENGTH] = {};
		uint32_t length = 0;
		if (XR_SUCCEEDED(xrPathToString(m_instance, state.interactionProfile, XR_MAX_PATH_LENGTH, &length, profile)))
			Logger->info("OpenXR: {} controller: {}", hand, profile);
		found = true;
	}
	return found;
}

void OpenXRControllers::OnInteractionProfileChanged()
{
	if (m_session == XR_NULL_HANDLE)
		return;
	if (HasController())
		AttachJoystick();
	else
		DetachJoystick();
}

void OpenXRControllers::AttachJoystick()
{
#if SDL_VERSION_ATLEAST(2, 0, 14)
	if (m_joystick != nullptr)
		return;
	if (SDL_InitSubSystem(SDL_INIT_JOYSTICK) < 0)
	{
		Logger->warn("OpenXR: no joystick for the controllers. SDL Error: {}", SDL_GetError());
		return;
	}
#if SDL_VERSION_ATLEAST(2, 24, 0)
	SDL_VirtualJoystickDesc desc;
	SDL_zero(desc);
	desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
	desc.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
	desc.naxes = kAxisCount;
	desc.nbuttons = kButtonCount;
	desc.name = "OpenXR controllers";
	const int deviceIndex = SDL_JoystickAttachVirtualEx(&desc);
#else
	const int deviceIndex = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, kAxisCount, kButtonCount, 0);
#endif
	if (deviceIndex < 0)
	{
		Logger->warn("OpenXR: no joystick for the controllers. SDL Error: {}", SDL_GetError());
		SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
		return;
	}
	m_joystick = SDL_JoystickOpen(deviceIndex);
	if (m_joystick == nullptr)
	{
		Logger->warn("OpenXR: the controllers' joystick could not be opened. SDL Error: {}", SDL_GetError());
		SDL_JoystickDetachVirtual(deviceIndex);
		SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
		return;
	}
	m_joystickId = SDL_JoystickInstanceID(m_joystick);
	WriteJoystick(false);   // all released (the triggers too) before the game reads it
	Logger->info("OpenXR: the controllers are joystick {} (in place of the gamepad)", deviceIndex);
	gamepad_vr_attach(deviceIndex);
#endif
}

void OpenXRControllers::DetachJoystick()
{
#if SDL_VERSION_ATLEAST(2, 0, 14)
	if (m_joystick == nullptr)
		return;
	SDL_JoystickClose(m_joystick);
	m_joystick = nullptr;
	// its device index may have moved since (other joysticks came or went): found by its instance
	for (int i = 0; i < SDL_NumJoysticks(); i++)
	{
		if (SDL_JoystickGetDeviceInstanceID(i) == m_joystickId && SDL_JoystickIsVirtual(i))
		{
			SDL_JoystickDetachVirtual(i);
			break;
		}
	}
	m_joystickId = -1;
	Logger->info("OpenXR: the controllers' joystick is gone");
	gamepad_vr_detach();
	SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
#endif
}

// ── Frame ────────────────────────────────────────────────────────────────────────────────────────────────────
void OpenXRControllers::Update(bool focused)
{
	if (m_session == XR_NULL_HANDLE)
		return;

	// synced also before there is a joystick: the runtime picks the controllers' profile once the actions are synced
	if (focused)
	{
		XrActiveActionSet activeSet{ m_actionSet, XR_NULL_PATH };
		XrActionsSyncInfo syncInfo{ XR_TYPE_ACTIONS_SYNC_INFO };
		syncInfo.countActiveActionSets = 1;
		syncInfo.activeActionSets = &activeSet;
		// XR_SESSION_NOT_FOCUSED (also a success code) counts as not focused: all released
		focused = xrSyncActions(m_session, &syncInfo) == XR_SUCCESS;
	}
	m_focused = focused;
	WriteJoystick(focused);
}

bool OpenXRControllers::LocateAim(Hand hand, XrSpace baseSpace, XrTime time, XrPosef& pose) const
{
	if (!m_focused || m_joystick == nullptr || m_aimSpaces[hand] == XR_NULL_HANDLE)
		return false;
	XrSpaceLocation location{ XR_TYPE_SPACE_LOCATION };
	constexpr XrSpaceLocationFlags kValid = XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT;
	if (XR_FAILED(xrLocateSpace(m_aimSpaces[hand], baseSpace, time, &location)) || (location.locationFlags & kValid) != kValid)
		return false;
	pose = location.pose;
	return true;
}

// The actions' states into the joystick; not focused: all released
void OpenXRControllers::WriteJoystick(bool focused)
{
#if SDL_VERSION_ATLEAST(2, 0, 14)
	if (m_joystick == nullptr)
		return;
	XrActionStateGetInfo getInfo{ XR_TYPE_ACTION_STATE_GET_INFO };

	for (int i = 0; i < StickCount; i++)
	{
		XrActionStateVector2f state{ XR_TYPE_ACTION_STATE_VECTOR2F };
		getInfo.action = m_sticks[i];
		const bool active = focused && XR_SUCCEEDED(xrGetActionStateVector2f(m_session, &getInfo, &state)) && state.isActive;
		// OpenXR's up is +, the Xbox pad's (as SDL shows it) is -
		SDL_JoystickSetVirtualAxis(m_joystick, kStickAxes[i][0], active ? StickAxis(state.currentState.x) : 0);
		SDL_JoystickSetVirtualAxis(m_joystick, kStickAxes[i][1], active ? StickAxis(-state.currentState.y) : 0);
	}

	for (int i = 0; i < TriggerCount; i++)
	{
		XrActionStateFloat state{ XR_TYPE_ACTION_STATE_FLOAT };
		getInfo.action = m_triggers[i];
		const bool active = focused && XR_SUCCEEDED(xrGetActionStateFloat(m_session, &getInfo, &state)) && state.isActive;
		m_triggerValues[i] = TriggerAxis(active ? state.currentState : 0.0f);
		SDL_JoystickSetVirtualAxis(m_joystick, kTriggerAxes[i], m_triggerValues[i]);
	}

	for (int i = 0; i < ButtonCount; i++)
	{
		XrActionStateBoolean state{ XR_TYPE_ACTION_STATE_BOOLEAN };
		getInfo.action = m_buttons[i];
		const bool pressed = focused && XR_SUCCEEDED(xrGetActionStateBoolean(m_session, &getInfo, &state)) && state.isActive
			&& state.currentState;
		SDL_JoystickSetVirtualButton(m_joystick, kButtonIndex[i], pressed ? SDL_PRESSED : SDL_RELEASED);
	}
#endif
}

// ── Shut down ────────────────────────────────────────────────────────────────────────────────────────────────
void OpenXRControllers::DetachSession()
{
	DetachJoystick();
	for (XrSpace& space : m_aimSpaces)
	{
		if (space != XR_NULL_HANDLE)
			xrDestroySpace(space);
		space = XR_NULL_HANDLE;
	}
	m_focused = false;
	m_session = XR_NULL_HANDLE;
}

void OpenXRControllers::Destroy()
{
	DetachSession();
	if (m_actionSet != XR_NULL_HANDLE)
		xrDestroyActionSet(m_actionSet);   // its actions with it
	m_actionSet = XR_NULL_HANDLE;
	for (XrAction& action : m_sticks)
		action = XR_NULL_HANDLE;
	for (XrAction& action : m_triggers)
		action = XR_NULL_HANDLE;
	for (XrAction& action : m_buttons)
		action = XR_NULL_HANDLE;
	for (XrAction& action : m_aims)
		action = XR_NULL_HANDLE;
	m_instance = XR_NULL_HANDLE;
}
