#pragma once
#ifndef OPENXRRENDERER_H
#define OPENXRRENDERER_H

#include "VulkanPolygonRenderer.h"
#include "OpenXRControllers.h"

#define XR_USE_GRAPHICS_API_VULKAN
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

// The Vulkan renderer for a VR headset, through OpenXR (any runtime: SteamVR, Meta, Monado, a simulator).
//
// Each frame it waits for the headset, locates the head and sends its orientation with E_VR_HEAD_POSE: the game's VR
// code (Vr.cpp) turns it into the original head tracker's angles, which steer the camera as the original's tracker did.
// While the headset tracks, GameRenderHW draws the two eyes with the original VR mode's camera code and sends them as a
// 1 x 2 grid. Those two cells are drawn into a side by side stereo image (each eye the whole frame: its view and the HUD
// at the game resolution), copied (scaled) into the headset's left and right images, and shown in the window as a mirror.
// Every other frame (the menus, briefings, the map: one view) goes the same way into a flat screen floating in front of
// the player (a quad layer), so the headset always shows the game rather than the runtime's own home or dashboard.
// In play, a carpet (vr/Carpet-Day.png, -Night or -Cave by the level's type) is under the player, where they sit: a
// grid waving gently (carpet.vert), drawn into each eye over the game's view and under the HUD.
// The hand controllers are read each frame too (OpenXRControllers) and given to the game as a joystick. Where they point
// on the flat screen or the HUD's panel (the in-game menus are on it) moves the game's mouse outside flight, and a laser
// beam (a thin quad layer) shows where the hand that moves it points.
//
// Without an OpenXR runtime or a headset it renders to the window as the base renderer does.
class OpenXRRenderer : public VulkanPolygonRenderer
{
public:
	OpenXRRenderer(std::string shaderFolder, bool enableValidation = false);
	~OpenXRRenderer() override;

	bool Init(SDL_Window* window, int windowWidth, int windowHeight) override;
	void Shutdown() override;
	// The HUD's panel, which moves with the head (openXR hudDistance, hudAngle): metres in front, degrees wide
	void SetHudPanel(float distance, float angle) { m_hudDistance = distance; m_hudAngle = angle; }
	// The carpet under the player (openXR carpetHeight): metres below the eyes (0: none), and its pictures (PNGs), one per
	// level type: day, night, cave. Before Init
	void SetCarpet(float height, const std::string& dayImagePath, const std::string& nightImagePath, const std::string& caveImagePath);
	// Which carpet is drawn: the level's type, 0 day, 1 night, 2 cave (MapType_t). Each frame
	void SetCarpetLevelType(int levelType) { m_carpetLevelType = levelType; }

protected:
	std::vector<std::string> GetRequiredInstanceExtensions() override;
	std::vector<std::string> GetRequiredDeviceExtensions() override;
	VkPhysicalDevice GetRequiredPhysicalDevice(VkInstance instance) override;
	bool CreateExtraResources() override;
	void OnBeginFrame() override;
	void OnFrameSubmitted() override;
	FrameCells GetFrameCells(const SDL_Rect& srcRect, const SDL_Rect& destRect) override;
	void BeginCellsRenderPass(VkCommandBuffer commandBuffer, const VkClearValue& clearColor) override;
	void EndCellsRenderPass(VkCommandBuffer commandBuffer, const VkClearValue& clearColor) override;
	void DrawCellViews(VkCommandBuffer commandBuffer, size_t cell, size_t view) override;
	bool DrawHudInCells() const override;

private:
	static constexpr uint32_t kEyeCount = 2;

	// One headset image per eye
	struct EyeSwapchain
	{
		XrSwapchain handle = XR_NULL_HANDLE;
		int32_t width = 0;
		int32_t height = 0;
		std::vector<XrSwapchainImageVulkanKHR> images;
		uint32_t acquiredIndex = 0;
		bool acquired = false;
	};

	// OpenXR
	bool CreateXrInstance();
	bool CreateXrSession();
	bool CreateEyeSwapchains();
	bool CreateSwapchain(EyeSwapchain& swapchain, int64_t format, XrSwapchainCreateFlags createFlags = 0);
	void DestroyXrSession();
	void DestroyXrInstance();
	void PollXrEvents();
	void EndXrFrame(bool submit);
	void SendHeadPose(bool active, const XrPosef* pose = nullptr);
	void UpdatePointer();
	// The laser beam from the hand that moves the mouse
	void PlaceBeam(const XrPosef& aim, float length, XrSpace space);
	bool CreateBeam();
	std::vector<std::string> GetXrVulkanExtensions(const char* functionName);

	// The stereo image the eyes' cells are drawn into (or, for a flat frame, its one cell)
	bool CreateStereoRenderPass();
	bool EnsureStereoTarget(uint32_t width, uint32_t height);
	void CopyEyesToHeadset(VkCommandBuffer commandBuffer);
	void CopyScreenToHeadset(VkCommandBuffer commandBuffer);
	void DrawMirror(VkCommandBuffer commandBuffer);
	// The HUD on its own layer, a panel in front of the head: drawn alone (on transparent black) into m_hudTarget,
	// copied into its headset image
	bool HudPanelActive() const;
	XrPosef HudPanelPose() const;
	float HudPanelWidth() const;   // metres
	bool EnsureHudTarget(uint32_t width, uint32_t height);
	void DrawHudPanel(VkCommandBuffer commandBuffer);
	// The carpet: its pictures as textures, and the pipeline that draws it (into the stereo image's render pass)
	struct Carpet;
	bool CreateCarpetResources();
	bool CreateCarpetPipeline();
	bool UploadCarpet(Carpet& carpet);
	void DestroyCarpetResources();
	void DrawCarpet(VkCommandBuffer commandBuffer, uint32_t eye);

	XrInstance m_xrInstance = XR_NULL_HANDLE;
	XrSystemId m_systemId = XR_NULL_SYSTEM_ID;
	XrSession m_session = XR_NULL_HANDLE;
	XrSpace m_localSpace = XR_NULL_HANDLE;   // where the head was when the session started: the game's straight ahead
	XrSpace m_viewSpace = XR_NULL_HANDLE;    // the head
	XrSessionState m_sessionState = XR_SESSION_STATE_UNKNOWN;
	bool m_sessionRunning = false;
	bool m_xrFrameBegun = false;
	XrFrameState m_frameState{ XR_TYPE_FRAME_STATE };
	XrView m_views[kEyeCount]{};           // located this frame: the game draws them next
	XrView m_renderedViews[kEyeCount]{};   // located the frame before: the ones the eyes being drawn were made for
	bool m_viewsValid = false;
	bool m_renderedViewsValid = false;
	EyeSwapchain m_eyes[kEyeCount];
	EyeSwapchain m_screen;   // the flat screen's image (menus and the other one-view frames)
	XrPosef m_headPose{};      // the head this frame (in m_localSpace)
	bool m_headPoseValid = false;
	XrPosef m_screenPose{};    // where the flat screen floats: in front of the head when the flat frames began
	bool m_screenPlaced = false;
	bool m_headPoseActive = false;
	OpenXRControllers m_controllers;   // the hand controllers: a joystick for the game

	int64_t m_xrFormat = 0;            // the headset images' format (CreateEyeSwapchains)
	EyeSwapchain m_beam;               // the laser beam's picture, written once
	bool m_beamTried = false;          // CreateBeam was called this session
	XrSpace m_beamSpace = XR_NULL_HANDLE;   // this frame's beam: the space it is placed in (none: no beam)
	XrPosef m_beamPose{};
	XrExtent2Df m_beamSize{ 0.0f, 0.0f };

	VkRenderPass m_stereoRenderPass = VK_NULL_HANDLE;
	ColourTarget m_stereoTarget;
	VkExtent2D m_stereoExtent{ 0, 0 };

	EyeSwapchain m_hud;            // the HUD panel's headset image (with its alpha)
	ColourTarget m_hudTarget;      // the HUD drawn alone, then copied into m_hud
	VkExtent2D m_hudExtent{ 0, 0 };
	float m_hudDistance = 2.0f;
	float m_hudAngle = 40.0f;
	bool m_hudCopied = false;      // this frame's HUD is in m_hud's image
	float m_hudAspect = 1.0f;      // the HUD's width / height: the panel's shape

	// The carpets, one per level type (day, night, cave): each picture a mipmapped texture
	static constexpr int kCarpetCount = 3;
	struct Carpet
	{
		std::vector<uint8_t> pixels;   // the picture (RGBA), as read
		uint32_t imageWidth = 0;
		uint32_t imageHeight = 0;
		VkImage image = VK_NULL_HANDLE;
		VmaAllocation allocation = VK_NULL_HANDLE;
		VkImageView view = VK_NULL_HANDLE;
		VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
		bool ready = false;            // its texture is uploaded: it can be drawn
	};
	Carpet m_carpets[kCarpetCount];
	int m_carpetLevelType = 0;             // the level's type (0 day, 1 night, 2 cave): its carpet is drawn
	float m_carpetDrop = 0.8f;             // metres below the eyes (where they were when the session started)
	VkSampler m_carpetSampler = VK_NULL_HANDLE;
	VkDescriptorPool m_carpetDescriptorPool = VK_NULL_HANDLE;
	VkPipelineLayout m_carpetPipelineLayout = VK_NULL_HANDLE;
	VkPipeline m_carpetPipeline = VK_NULL_HANDLE;
	uint64_t m_carpetStartTicks = 0;       // SDL_GetPerformanceCounter when the carpet began waving

	// This frame
	bool m_frameStereo = false;    // the game sent the eyes (1 x 2) and they go into the stereo image
	bool m_frameScreen = false;    // the game sent one view (a menu...): it goes into the stereo image, then the flat screen
	bool m_eyesCopied = false;     // the eyes are in the headset's images
	bool m_screenCopied = false;   // the frame is in the flat screen's image
	float m_screenAspect = 4.0f / 3.0f;   // the flat frame's width / height: the screen's shape
	FrameCells m_frameCells;
	SDL_Rect m_frameSrcRect{ 0, 0, 0, 0 };
	SDL_Rect m_frameDestRect{ 0, 0, 0, 0 };
};

#endif //OPENXRRENDERER_H
