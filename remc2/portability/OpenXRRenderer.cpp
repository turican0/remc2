#include "OpenXRRenderer.h"
#include "OpenXRDevice.h"
#include "port_sdl_joystick.h"
#include "../shared/VrHeadPose.h"
#include "../utilities/BitmapIO.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>

namespace
{
	struct Vec3
	{
		float x, y, z;
	};

	// v rotated by the unit quaternion q
	Vec3 Rotate(const XrQuaternionf& q, const Vec3& v)
	{
		// t = 2 * cross(q.xyz, v); v' = v + q.w * t + cross(q.xyz, t)
		const Vec3 t{ 2.0f * (q.y * v.z - q.z * v.y), 2.0f * (q.z * v.x - q.x * v.z), 2.0f * (q.x * v.y - q.y * v.x) };
		return Vec3{
			v.x + q.w * t.x + (q.y * t.z - q.z * t.y),
			v.y + q.w * t.y + (q.z * t.x - q.x * t.z),
			v.z + q.w * t.z + (q.x * t.y - q.y * t.x) };
	}

	// Where a hand's aim (from its position along its -z) meets a panel (its middle at panel, facing its +z), both in the
	// same space: x and y 0..1 from the panel's top left, and how far from the hand. A little beside the panel counts as
	// its edge
	bool AimAtPanel(const XrPosef& aim, const XrPosef& panel, float width, float height, float& x, float& y, float& distance)
	{
		constexpr float kMargin = 0.05f;   // of the panel's size
		const XrQuaternionf& q = panel.orientation;
		const XrQuaternionf toPanel{ -q.x, -q.y, -q.z, q.w };
		const Vec3 origin = Rotate(toPanel, Vec3{ aim.position.x - panel.position.x, aim.position.y - panel.position.y,
			aim.position.z - panel.position.z });
		const Vec3 direction = Rotate(toPanel, Rotate(aim.orientation, Vec3{ 0.0f, 0.0f, -1.0f }));
		// in front of the panel and pointing at it
		if (origin.z <= 0.0f || direction.z > -0.001f || width <= 0.0f || height <= 0.0f)
			return false;
		distance = -origin.z / direction.z;
		x = (origin.x + direction.x * distance) / width + 0.5f;
		y = 0.5f - (origin.y + direction.y * distance) / height;
		if (x < -kMargin || x > 1.0f + kMargin || y < -kMargin || y > 1.0f + kMargin)
			return false;
		x = (std::clamp)(x, 0.0f, 1.0f);
		y = (std::clamp)(y, 0.0f, 1.0f);
		return true;
	}

	template <typename T>
	bool GetXrFunction(XrInstance instance, const char* name, T& function)
	{
		return XR_SUCCEEDED(xrGetInstanceProcAddr(instance, name, reinterpret_cast<PFN_xrVoidFunction*>(&function))) && function;
	}

	// The flat screen (menus...): its image, and its size and distance: about 60 degrees wide, in front of the head
	// (EndXrFrame places it)
	constexpr uint32_t kScreenImageWidth = 1920;
	constexpr uint32_t kScreenImageHeight = 1440;
	constexpr float kScreenDistance = 2.0f;   // metres
	constexpr float kScreenWidth = 2.4f;      // metres

	// The laser beam from the hand that moves the mouse: a thin strip, its picture red with soft sides, fading a little
	// towards its far end so the game's pointer shows through it
	constexpr uint32_t kBeamImageWidth = 8;
	constexpr uint32_t kBeamImageHeight = 64;
	constexpr float kBeamWidth = 0.008f;        // metres, the soft sides included
	constexpr float kBeamFreeLength = 1.5f;     // metres, when it points beside the panel

	// The carpet under the player: its picture's long side (its width) along straight ahead, the player sitting behind
	// its middle so more of it is in front. Metres
	constexpr float kCarpetLength = 2.0f;
	constexpr float kCarpetWidth = 1.0f;
	constexpr float kCarpetForward = 0.4f;      // its middle in front of the eyes
	constexpr float kCarpetWaveHeight = 0.035f; // how far its waves rise and fall, away from where the player sits
	constexpr uint32_t kCarpetVertexCount = 48 * 24 * 6;   // carpet.vert's grid: kColumns * kRows quads, 6 vertices each

	// carpet.vert's push constants
	struct CarpetPushConstants
	{
		float viewProjection[16];   // column-major
		float carpet[4];            // length, width, metres below the eyes, its middle in front of the eyes
		float wave[4];              // time (seconds), wave height (metres)
	};

	VkShaderModule CreateCarpetShaderModule(VkDevice device, const std::vector<char>& code)
	{
		VkShaderModuleCreateInfo createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		createInfo.codeSize = code.size();
		createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());
		VkShaderModule module = VK_NULL_HANDLE;
		if (vkCreateShaderModule(device, &createInfo, nullptr, &module) != VK_SUCCESS)
			return VK_NULL_HANDLE;
		return module;
	}

	// The headset's local space to an eye's clip space (column-major), for the pose and field of view the eye was drawn
	// with. Vulkan's clip space: y down, depth 0 to 1 (a near plane at 5 cm, no far plane: nothing is depth tested)
	void EyeViewProjection(const XrView& view, float out[16])
	{
		// The view: the eye's pose undone, R^-1 (p - t)
		const XrQuaternionf& q = view.pose.orientation;
		const XrQuaternionf inverse{ -q.x, -q.y, -q.z, q.w };
		const Vec3 axes[3] = { Rotate(inverse, Vec3{ 1, 0, 0 }), Rotate(inverse, Vec3{ 0, 1, 0 }), Rotate(inverse, Vec3{ 0, 0, 1 }) };
		const Vec3 position = Rotate(inverse, Vec3{ view.pose.position.x, view.pose.position.y, view.pose.position.z });
		// Row r of the view matrix: (axes[0].r, axes[1].r, axes[2].r, -position.r)
		float v[3][4] = {
			{ axes[0].x, axes[1].x, axes[2].x, -position.x },
			{ axes[0].y, axes[1].y, axes[2].y, -position.y },
			{ axes[0].z, axes[1].z, axes[2].z, -position.z } };

		// The projection, from the field of view's tangents (the eye's image spans tanLeft..tanRight, tanUp at its top)
		const float l = std::tan(view.fov.angleLeft), r = std::tan(view.fov.angleRight);
		const float u = std::tan(view.fov.angleUp), d = std::tan(view.fov.angleDown);
		const float nearPlane = 0.05f;
		// clip = P * (x, y, z, 1) with w = -z
		float p[4][4] = {
			{ 2.0f / (r - l), 0.0f, (r + l) / (r - l), 0.0f },
			{ 0.0f, -2.0f / (u - d), -(u + d) / (u - d), 0.0f },
			{ 0.0f, 0.0f, 0.0f, nearPlane },
			{ 0.0f, 0.0f, -1.0f, 0.0f } };

		for (int row = 0; row < 4; row++)
		{
			for (int column = 0; column < 4; column++)
			{
				float sum = 0.0f;
				for (int k = 0; k < 3; k++)
					sum += p[row][k] * v[k][column];
				if (column == 3)
					sum += p[row][3];
				out[column * 4 + row] = sum;
			}
		}
	}

	void ImageBarrier(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout,
		VkPipelineStageFlags srcStage, VkAccessFlags srcAccess, VkPipelineStageFlags dstStage, VkAccessFlags dstAccess)
	{
		VkImageMemoryBarrier imageBarrier{};
		imageBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
		imageBarrier.oldLayout = oldLayout;
		imageBarrier.newLayout = newLayout;
		imageBarrier.srcAccessMask = srcAccess;
		imageBarrier.dstAccessMask = dstAccess;
		imageBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		imageBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		imageBarrier.image = image;
		imageBarrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		vkCmdPipelineBarrier(commandBuffer, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &imageBarrier);
	}

	// src (the stereo image, readable) scaled into an OpenXR swapchain image (handed over as a colour attachment)
	void BlitIntoXrImage(VkCommandBuffer commandBuffer, VkImage src, const SDL_Rect& srcArea, VkImage dst, int32_t dstWidth, int32_t dstHeight)
	{
		ImageBarrier(commandBuffer, dst, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);

		VkImageBlit blit{};
		blit.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		blit.srcOffsets[0] = { srcArea.x, srcArea.y, 0 };
		blit.srcOffsets[1] = { srcArea.x + srcArea.w, srcArea.y + srcArea.h, 1 };
		blit.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		blit.dstOffsets[0] = { 0, 0, 0 };
		blit.dstOffsets[1] = { dstWidth, dstHeight, 1 };
		vkCmdBlitImage(commandBuffer, src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
			dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);

		// OpenXR takes it back as a colour attachment
		ImageBarrier(commandBuffer, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);
	}
}

// A short-lived instance (no graphics needed) to ask for the headset and its eyes' size
OpenXREyeSize QueryOpenXREyeSize()
{
	OpenXREyeSize result;
	uint32_t extensionCount = 0;
	if (XR_FAILED(xrEnumerateInstanceExtensionProperties(nullptr, 0, &extensionCount, nullptr)))
		return result;   // no runtime

	XrInstanceCreateInfo createInfo{ XR_TYPE_INSTANCE_CREATE_INFO };
	std::strncpy(createInfo.applicationInfo.applicationName, "remc2", XR_MAX_APPLICATION_NAME_SIZE - 1);
	createInfo.applicationInfo.applicationVersion = 1;
	std::strncpy(createInfo.applicationInfo.engineName, "remc2", XR_MAX_ENGINE_NAME_SIZE - 1);
	createInfo.applicationInfo.engineVersion = 1;
	createInfo.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
	XrInstance instance = XR_NULL_HANDLE;
	if (XR_FAILED(xrCreateInstance(&createInfo, &instance)))
		return result;

	XrSystemGetInfo systemInfo{ XR_TYPE_SYSTEM_GET_INFO };
	systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
	XrSystemId systemId = XR_NULL_SYSTEM_ID;
	uint32_t viewCount = 0;
	if (XR_SUCCEEDED(xrGetSystem(instance, &systemInfo, &systemId)) &&
		XR_SUCCEEDED(xrEnumerateViewConfigurationViews(instance, systemId, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &viewCount, nullptr)) &&
		viewCount > 0)
	{
		std::vector<XrViewConfigurationView> views(viewCount, XrViewConfigurationView{ XR_TYPE_VIEW_CONFIGURATION_VIEW });
		if (XR_SUCCEEDED(xrEnumerateViewConfigurationViews(instance, systemId, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
			viewCount, &viewCount, views.data())) && views[0].recommendedImageRectWidth > 0 && views[0].recommendedImageRectHeight > 0)
		{
			result.found = true;
			result.width = (int)views[0].recommendedImageRectWidth;
			result.height = (int)views[0].recommendedImageRectHeight;
		}
	}
	xrDestroyInstance(instance);
	return result;
}

OpenXRRenderer::OpenXRRenderer(std::string shaderFolder, bool enableValidation)
	: VulkanPolygonRenderer(shaderFolder, enableValidation)
{
}

OpenXRRenderer::~OpenXRRenderer()
{
	// The base destructor can't reach this class's resources (it would call its own Shutdown), so free them here
	Shutdown();
	DestroyXrSession();   // Init may have stopped after creating it
	DestroyXrInstance();
}

// ── Set up ───────────────────────────────────────────────────────────────────────────────────────────────────
// The carpets' pictures are read now; they go into the headset once the session runs (UploadCarpet)
void OpenXRRenderer::SetCarpet(float height, const std::string& dayImagePath, const std::string& nightImagePath, const std::string& caveImagePath)
{
	m_carpetDrop = height;
	const std::string* paths[kCarpetCount] = { &dayImagePath, &nightImagePath, &caveImagePath };
	for (int i = 0; i < kCarpetCount; i++)
	{
		Carpet& carpet = m_carpets[i];
		carpet.pixels.clear();
		carpet.imageWidth = carpet.imageHeight = 0;
		if (height <= 0.0f)
			continue;
		RGBAImage image;
		if (!BitmapIO::ReadImagePNG(paths[i]->c_str(), image) || image.width <= 0 || image.height <= 0)
		{
			Logger->warn("OpenXR: could not read the carpet's picture {}", *paths[i]);
			continue;
		}
		carpet.pixels = std::move(image.pixels);
		carpet.imageWidth = (uint32_t)image.width;
		carpet.imageHeight = (uint32_t)image.height;
	}
}

bool OpenXRRenderer::Init(SDL_Window* window, int windowWidth, int windowHeight)
{
	// The OpenXR instance first: it says which Vulkan extensions and GPU the headset needs
	if (!CreateXrInstance())
		Logger->warn("OpenXR: no headset, rendering to the window only");
	return VulkanPolygonRenderer::Init(window, windowWidth, windowHeight);
}

bool OpenXRRenderer::CreateXrInstance()
{
	// Is there a runtime (and does it do Vulkan)?
	uint32_t extensionCount = 0;
	if (XR_FAILED(xrEnumerateInstanceExtensionProperties(nullptr, 0, &extensionCount, nullptr)))
	{
		Logger->warn("OpenXR: no runtime installed or active");
		return false;
	}
	std::vector<XrExtensionProperties> extensions(extensionCount, XrExtensionProperties{ XR_TYPE_EXTENSION_PROPERTIES });
	xrEnumerateInstanceExtensionProperties(nullptr, extensionCount, &extensionCount, extensions.data());
	const bool hasVulkan = std::any_of(extensions.begin(), extensions.end(), [](const XrExtensionProperties& extension) {
		return std::strcmp(extension.extensionName, XR_KHR_VULKAN_ENABLE_EXTENSION_NAME) == 0;
		});
	if (!hasVulkan)
	{
		Logger->warn("OpenXR: the runtime does not support Vulkan ({})", XR_KHR_VULKAN_ENABLE_EXTENSION_NAME);
		return false;
	}

	const char* enabledExtensions[] = { XR_KHR_VULKAN_ENABLE_EXTENSION_NAME };
	XrInstanceCreateInfo createInfo{ XR_TYPE_INSTANCE_CREATE_INFO };
	std::strncpy(createInfo.applicationInfo.applicationName, "remc2", XR_MAX_APPLICATION_NAME_SIZE - 1);
	createInfo.applicationInfo.applicationVersion = 1;
	std::strncpy(createInfo.applicationInfo.engineName, "remc2", XR_MAX_ENGINE_NAME_SIZE - 1);
	createInfo.applicationInfo.engineVersion = 1;
	createInfo.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);   // 1.0: every runtime takes it
	createInfo.enabledExtensionCount = 1;
	createInfo.enabledExtensionNames = enabledExtensions;
	if (XR_FAILED(xrCreateInstance(&createInfo, &m_xrInstance)))
	{
		Logger->warn("OpenXR: could not create an instance");
		m_xrInstance = XR_NULL_HANDLE;
		return false;
	}

	XrInstanceProperties properties{ XR_TYPE_INSTANCE_PROPERTIES };
	if (XR_SUCCEEDED(xrGetInstanceProperties(m_xrInstance, &properties)))
		Logger->info("OpenXR: runtime {}", properties.runtimeName);

	XrSystemGetInfo systemInfo{ XR_TYPE_SYSTEM_GET_INFO };
	systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
	if (XR_FAILED(xrGetSystem(m_xrInstance, &systemInfo, &m_systemId)))
	{
		Logger->warn("OpenXR: no headset connected");
		DestroyXrInstance();
		return false;
	}

	// The runtime must be asked for its Vulkan requirements before a session is created
	PFN_xrGetVulkanGraphicsRequirementsKHR getRequirements = nullptr;
	XrGraphicsRequirementsVulkanKHR requirements{ XR_TYPE_GRAPHICS_REQUIREMENTS_VULKAN_KHR };
	if (!GetXrFunction(m_xrInstance, "xrGetVulkanGraphicsRequirementsKHR", getRequirements) ||
		XR_FAILED(getRequirements(m_xrInstance, m_systemId, &requirements)))
	{
		Logger->warn("OpenXR: could not get the headset's Vulkan requirements");
		DestroyXrInstance();
		return false;
	}

	// Each eye's recommended image size
	uint32_t viewCount = 0;
	xrEnumerateViewConfigurationViews(m_xrInstance, m_systemId, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &viewCount, nullptr);
	std::vector<XrViewConfigurationView> views(viewCount, XrViewConfigurationView{ XR_TYPE_VIEW_CONFIGURATION_VIEW });
	if (viewCount < kEyeCount ||
		XR_FAILED(xrEnumerateViewConfigurationViews(m_xrInstance, m_systemId, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
			viewCount, &viewCount, views.data())))
	{
		Logger->warn("OpenXR: the headset has no stereo view");
		DestroyXrInstance();
		return false;
	}
	for (uint32_t eye = 0; eye < kEyeCount; eye++)
	{
		m_eyes[eye].width = (int32_t)views[eye].recommendedImageRectWidth;
		m_eyes[eye].height = (int32_t)views[eye].recommendedImageRectHeight;
	}

	XrSystemProperties systemProperties{ XR_TYPE_SYSTEM_PROPERTIES };
	if (XR_SUCCEEDED(xrGetSystemProperties(m_xrInstance, m_systemId, &systemProperties)))
		Logger->info("OpenXR: headset {}, {}x{} per eye", systemProperties.systemName, m_eyes[0].width, m_eyes[0].height);

	// The hand controllers' actions and bindings (before the session)
	if (!m_controllers.Create(m_xrInstance))
		Logger->warn("OpenXR: could not set up the controllers' actions: no controllers");
	return true;
}

// The runtime lists its Vulkan extensions as one space separated string
std::vector<std::string> OpenXRRenderer::GetXrVulkanExtensions(const char* functionName)
{
	std::vector<std::string> result;
	if (m_xrInstance == XR_NULL_HANDLE)
		return result;

	PFN_xrGetVulkanInstanceExtensionsKHR getExtensions = nullptr;   // the device one has the same signature
	uint32_t size = 0;
	if (!GetXrFunction(m_xrInstance, functionName, getExtensions) ||
		XR_FAILED(getExtensions(m_xrInstance, m_systemId, 0, &size, nullptr)) || size == 0)
		return result;
	std::string list(size, '\0');
	if (XR_FAILED(getExtensions(m_xrInstance, m_systemId, size, &size, list.data())))
		return result;

	std::istringstream stream(list.c_str());
	std::string extension;
	while (stream >> extension)
		result.push_back(extension);
	return result;
}

std::vector<std::string> OpenXRRenderer::GetRequiredInstanceExtensions()
{
	return GetXrVulkanExtensions("xrGetVulkanInstanceExtensionsKHR");
}

std::vector<std::string> OpenXRRenderer::GetRequiredDeviceExtensions()
{
	return GetXrVulkanExtensions("xrGetVulkanDeviceExtensionsKHR");
}

// The GPU the headset is connected to
VkPhysicalDevice OpenXRRenderer::GetRequiredPhysicalDevice(VkInstance instance)
{
	VkPhysicalDevice device = VK_NULL_HANDLE;
	PFN_xrGetVulkanGraphicsDeviceKHR getDevice = nullptr;
	if (m_xrInstance != XR_NULL_HANDLE && GetXrFunction(m_xrInstance, "xrGetVulkanGraphicsDeviceKHR", getDevice))
		getDevice(m_xrInstance, m_systemId, instance, &device);
	return device;
}

// Once the Vulkan device exists: the stereo image's render pass, then the session and the headset's images
bool OpenXRRenderer::CreateExtraResources()
{
	if (!CreateStereoRenderPass())
		return false;
	if (m_xrInstance != XR_NULL_HANDLE && !CreateCarpetResources())
	{
		Logger->warn("OpenXR: could not set up the carpet: no carpet");
		DestroyCarpetResources();
	}
	if (m_xrInstance != XR_NULL_HANDLE && (!CreateXrSession() || !CreateEyeSwapchains()))
	{
		Logger->warn("OpenXR: could not start a session, rendering to the window only");
		DestroyXrSession();
	}
	return true;
}

bool OpenXRRenderer::CreateXrSession()
{
	XrGraphicsBindingVulkanKHR binding{ XR_TYPE_GRAPHICS_BINDING_VULKAN_KHR };
	binding.instance = m_instance;
	binding.physicalDevice = m_physicalDevice;
	binding.device = m_device;
	binding.queueFamilyIndex = m_graphicsQueueFamily;
	binding.queueIndex = 0;

	XrSessionCreateInfo sessionInfo{ XR_TYPE_SESSION_CREATE_INFO };
	sessionInfo.next = &binding;
	sessionInfo.systemId = m_systemId;
	if (XR_FAILED(xrCreateSession(m_xrInstance, &sessionInfo, &m_session)))
	{
		m_session = XR_NULL_HANDLE;
		return false;
	}

	XrReferenceSpaceCreateInfo spaceInfo{ XR_TYPE_REFERENCE_SPACE_CREATE_INFO };
	spaceInfo.poseInReferenceSpace.orientation.w = 1.0f;
	spaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
	if (XR_FAILED(xrCreateReferenceSpace(m_session, &spaceInfo, &m_localSpace)))
		return false;
	spaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
	if (XR_FAILED(xrCreateReferenceSpace(m_session, &spaceInfo, &m_viewSpace)))
		return false;

	if (!m_controllers.AttachSession(m_session))
		Logger->warn("OpenXR: the controllers' actions could not be attached: no controllers");
	return true;
}

bool OpenXRRenderer::CreateEyeSwapchains()
{
	// The format the eyes are copied into: 8 bit, UNORM first (the game's colours are sRGB already: an SRGB image would
	// encode them twice and wash them out)
	uint32_t formatCount = 0;
	xrEnumerateSwapchainFormats(m_session, 0, &formatCount, nullptr);
	std::vector<int64_t> formats(formatCount);
	if (formatCount == 0 || XR_FAILED(xrEnumerateSwapchainFormats(m_session, formatCount, &formatCount, formats.data())))
		return false;
	const VkFormat preferred[] = { VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_B8G8R8A8_SRGB, VK_FORMAT_R8G8B8A8_SRGB };
	int64_t format = 0;
	for (VkFormat candidate : preferred)
	{
		if (std::find(formats.begin(), formats.end(), (int64_t)candidate) != formats.end())
		{
			format = candidate;
			break;
		}
	}
	if (format == 0)
	{
		Logger->warn("OpenXR: the headset takes none of the 8 bit colour formats");
		return false;
	}
	m_xrFormat = format;
	if (format == VK_FORMAT_B8G8R8A8_SRGB || format == VK_FORMAT_R8G8B8A8_SRGB)
		Logger->warn("OpenXR: the headset only takes sRGB images: the colours will look washed out");

	for (EyeSwapchain& eye : m_eyes)
	{
		if (!CreateSwapchain(eye, format))
			return false;
	}

	// The flat screen: without it the menus aren't in the headset, but the game still plays
	m_screen.width = (int32_t)kScreenImageWidth;
	m_screen.height = (int32_t)kScreenImageHeight;
	if (!CreateSwapchain(m_screen, format))
	{
		Logger->warn("OpenXR: could not create the menu screen's image: the menus show in the window only");
		if (m_screen.handle != XR_NULL_HANDLE)
			xrDestroySwapchain(m_screen.handle);
		m_screen = EyeSwapchain{};
	}

	// The HUD's panel, an eye's size (8 bit with alpha, as the eyes): without it the HUD goes into the eyes' images
	m_hud.width = m_eyes[0].width;
	m_hud.height = m_eyes[0].height;
	if (!CreateSwapchain(m_hud, format))
	{
		Logger->warn("OpenXR: could not create the HUD's image: the HUD is drawn into the eyes");
		if (m_hud.handle != XR_NULL_HANDLE)
			xrDestroySwapchain(m_hud.handle);
		m_hud = EyeSwapchain{};
	}
	return true;
}

bool OpenXRRenderer::CreateSwapchain(EyeSwapchain& swapchain, int64_t format, XrSwapchainCreateFlags createFlags)
{
	XrSwapchainCreateInfo swapchainInfo{ XR_TYPE_SWAPCHAIN_CREATE_INFO };
	swapchainInfo.createFlags = createFlags;
	swapchainInfo.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
	swapchainInfo.format = format;
	swapchainInfo.sampleCount = 1;
	swapchainInfo.width = (uint32_t)swapchain.width;
	swapchainInfo.height = (uint32_t)swapchain.height;
	swapchainInfo.faceCount = 1;
	swapchainInfo.arraySize = 1;
	swapchainInfo.mipCount = 1;
	if (XR_FAILED(xrCreateSwapchain(m_session, &swapchainInfo, &swapchain.handle)))
	{
		swapchain.handle = XR_NULL_HANDLE;
		return false;
	}

	uint32_t imageCount = 0;
	xrEnumerateSwapchainImages(swapchain.handle, 0, &imageCount, nullptr);
	swapchain.images.assign(imageCount, XrSwapchainImageVulkanKHR{ XR_TYPE_SWAPCHAIN_IMAGE_VULKAN_KHR });
	return imageCount != 0 && XR_SUCCEEDED(xrEnumerateSwapchainImages(swapchain.handle, imageCount, &imageCount,
		reinterpret_cast<XrSwapchainImageBaseHeader*>(swapchain.images.data())));
}

// The stereo image's render pass: as the window's (its format, one sample), read afterwards (the copy and the mirror)
bool OpenXRRenderer::CreateStereoRenderPass()
{
	VkAttachmentDescription colorAttachment{};
	colorAttachment.format = m_swapchainFormat;
	colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
	colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	colorAttachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

	VkAttachmentReference colorRef{ 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
	VkSubpassDescription subpass{};
	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = 1;
	subpass.pColorAttachments = &colorRef;

	// In: the previous frame's copy and mirror have finished reading it. Out: the mirror reads what was drawn (the copy
	// has its own barrier)
	VkSubpassDependency dependencies[2]{};
	dependencies[0].srcSubpass = VK_SUBPASS_EXTERNAL;
	dependencies[0].dstSubpass = 0;
	dependencies[0].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
	dependencies[0].srcAccessMask = 0;
	dependencies[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	dependencies[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	dependencies[1].srcSubpass = 0;
	dependencies[1].dstSubpass = VK_SUBPASS_EXTERNAL;
	dependencies[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	dependencies[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	dependencies[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
	dependencies[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

	VkRenderPassCreateInfo rpInfo{};
	rpInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	rpInfo.attachmentCount = 1;
	rpInfo.pAttachments = &colorAttachment;
	rpInfo.subpassCount = 1;
	rpInfo.pSubpasses = &subpass;
	rpInfo.dependencyCount = 2;
	rpInfo.pDependencies = dependencies;
	return vkCreateRenderPass(m_device, &rpInfo, nullptr, &m_stereoRenderPass) == VK_SUCCESS;
}

bool OpenXRRenderer::EnsureStereoTarget(uint32_t width, uint32_t height)
{
	if (m_stereoTarget.framebuffer && m_stereoExtent.width == width && m_stereoExtent.height == height)
		return true;
	// The other frame in flight may still be reading the old image
	vkDeviceWaitIdle(m_device);
	DestroyColourTarget(m_stereoTarget);
	m_stereoExtent = { 0, 0 };
	if (!CreateColourTarget(width, height, m_stereoRenderPass, m_stereoTarget, VK_NULL_HANDLE, VK_IMAGE_USAGE_TRANSFER_SRC_BIT))
	{
		DestroyColourTarget(m_stereoTarget);
		return false;
	}
	m_stereoExtent = { width, height };
	return true;
}

// The HUD drawn alone: a target as the stereo image's (its render pass), the game's size of one eye
bool OpenXRRenderer::EnsureHudTarget(uint32_t width, uint32_t height)
{
	if (m_hudTarget.framebuffer && m_hudExtent.width == width && m_hudExtent.height == height)
		return true;
	vkDeviceWaitIdle(m_device);
	DestroyColourTarget(m_hudTarget);
	m_hudExtent = { 0, 0 };
	if (!CreateColourTarget(width, height, m_stereoRenderPass, m_hudTarget, VK_NULL_HANDLE, VK_IMAGE_USAGE_TRANSFER_SRC_BIT))
	{
		DestroyColourTarget(m_hudTarget);
		return false;
	}
	m_hudExtent = { width, height };
	return true;
}

// ── Shut down ────────────────────────────────────────────────────────────────────────────────────────────────
void OpenXRRenderer::Shutdown()
{
	if (!m_initialized)
		return;

	vkDeviceWaitIdle(m_device);
	EndXrFrame(false);
	DestroyXrSession();   // before the Vulkan device it uses
	DestroyColourTarget(m_stereoTarget);
	m_stereoExtent = { 0, 0 };
	DestroyColourTarget(m_hudTarget);
	m_hudExtent = { 0, 0 };
	DestroyCarpetResources();
	vkDestroyRenderPass(m_device, m_stereoRenderPass, nullptr);
	m_stereoRenderPass = VK_NULL_HANDLE;
	VulkanPolygonRenderer::Shutdown();
}

void OpenXRRenderer::DestroyXrSession()
{
	SendHeadPose(false);
	for (EyeSwapchain* swapchain : { &m_eyes[0], &m_eyes[1], &m_screen, &m_hud, &m_beam })
	{
		if (swapchain->handle != XR_NULL_HANDLE)
			xrDestroySwapchain(swapchain->handle);
		swapchain->handle = XR_NULL_HANDLE;
		swapchain->images.clear();
		swapchain->acquired = false;
	}
	m_beamTried = false;
	m_beamSpace = XR_NULL_HANDLE;
	if (m_viewSpace != XR_NULL_HANDLE)
		xrDestroySpace(m_viewSpace);
	if (m_localSpace != XR_NULL_HANDLE)
		xrDestroySpace(m_localSpace);
	m_viewSpace = m_localSpace = XR_NULL_HANDLE;
	m_controllers.DetachSession();   // the controllers' joystick goes with the session
	if (m_session != XR_NULL_HANDLE)
	{
		if (m_sessionRunning)
			xrEndSession(m_session);
		xrDestroySession(m_session);
	}
	m_session = XR_NULL_HANDLE;
	m_sessionRunning = false;
	m_xrFrameBegun = false;
}

void OpenXRRenderer::DestroyXrInstance()
{
	m_controllers.Destroy();
	if (m_xrInstance != XR_NULL_HANDLE)
		xrDestroyInstance(m_xrInstance);
	m_xrInstance = XR_NULL_HANDLE;
	m_systemId = XR_NULL_SYSTEM_ID;
}

// ── Frame ────────────────────────────────────────────────────────────────────────────────────────────────────
void OpenXRRenderer::PollXrEvents()
{
	XrEventDataBuffer event{ XR_TYPE_EVENT_DATA_BUFFER };
	while (xrPollEvent(m_xrInstance, &event) == XR_SUCCESS)
	{
		if (event.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)
		{
			const auto& stateChanged = *reinterpret_cast<const XrEventDataSessionStateChanged*>(&event);
			m_sessionState = stateChanged.state;
			if (m_sessionState == XR_SESSION_STATE_READY)
			{
				XrSessionBeginInfo beginInfo{ XR_TYPE_SESSION_BEGIN_INFO };
				beginInfo.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
				m_sessionRunning = XR_SUCCEEDED(xrBeginSession(m_session, &beginInfo));
				Logger->info("OpenXR: session {}", m_sessionRunning ? "started" : "could not start");
			}
			else if (m_sessionState == XR_SESSION_STATE_STOPPING)
			{
				xrEndSession(m_session);
				m_sessionRunning = false;
				Logger->info("OpenXR: session stopped");
			}
			else if (m_sessionState == XR_SESSION_STATE_EXITING || m_sessionState == XR_SESSION_STATE_LOSS_PENDING)
			{
				m_sessionRunning = false;
			}
		}
		else if (event.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING)
		{
			m_sessionRunning = false;
		}
		else if (event.type == XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED)
		{
			// controllers picked up or put away: the game's joystick comes or goes
			m_controllers.OnInteractionProfileChanged();
		}
		event = XrEventDataBuffer{ XR_TYPE_EVENT_DATA_BUFFER };
	}
}

// Waits for the headset's next frame, sends where the head is looking, and takes this frame's headset images
void OpenXRRenderer::OnBeginFrame()
{
	if (m_session == XR_NULL_HANDLE)
		return;

	// The previous frame stopped before it was submitted (the window's image could not be taken): end it empty
	EndXrFrame(false);

	PollXrEvents();
	// The controllers into the game's joystick, read by the next PollSdlEvents (only focused: the session has the
	// input; otherwise they read as released)
	m_controllers.Update(m_sessionRunning && m_sessionState == XR_SESSION_STATE_FOCUSED);
	gamepad_vr_pointer(nullptr);   // no hand points until this frame's are located (UpdatePointer)
	m_beamSpace = XR_NULL_HANDLE;
	if (!m_sessionRunning)
	{
		SendHeadPose(false);
		return;
	}

	m_frameState = XrFrameState{ XR_TYPE_FRAME_STATE };
	XrFrameWaitInfo waitInfo{ XR_TYPE_FRAME_WAIT_INFO };
	if (XR_FAILED(xrWaitFrame(m_session, &waitInfo, &m_frameState)))
		return;
	XrFrameBeginInfo beginInfo{ XR_TYPE_FRAME_BEGIN_INFO };
	if (XR_FAILED(xrBeginFrame(m_session, &beginInfo)))
		return;
	m_xrFrameBegun = true;

	// The eyes the game drew for this frame were made with the head pose sent the frame before
	std::copy(std::begin(m_views), std::end(m_views), std::begin(m_renderedViews));
	m_renderedViewsValid = m_viewsValid;

	XrViewLocateInfo locateInfo{ XR_TYPE_VIEW_LOCATE_INFO };
	locateInfo.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
	locateInfo.displayTime = m_frameState.predictedDisplayTime;
	locateInfo.space = m_localSpace;
	XrViewState viewState{ XR_TYPE_VIEW_STATE };
	XrView views[kEyeCount] = { { XR_TYPE_VIEW }, { XR_TYPE_VIEW } };
	uint32_t viewCount = 0;
	m_viewsValid = XR_SUCCEEDED(xrLocateViews(m_session, &locateInfo, &viewState, kEyeCount, &viewCount, views)) &&
		viewCount == kEyeCount && (viewState.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT);
	if (m_viewsValid)
		std::copy(std::begin(views), std::end(views), std::begin(m_views));

	// The head (between the eyes) for the game's camera
	XrSpaceLocation head{ XR_TYPE_SPACE_LOCATION };
	m_headPoseValid = XR_SUCCEEDED(xrLocateSpace(m_viewSpace, m_localSpace, m_frameState.predictedDisplayTime, &head)) &&
		(head.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT);
	if (m_headPoseValid)
	{
		m_headPose = head.pose;
		if (!(head.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT))
			m_headPose.position = { 0.0f, 0.0f, 0.0f };
		SendHeadPose(true, &head.pose);
	}
	else
		SendHeadPose(false);

	UpdatePointer();

	if (!m_frameState.shouldRender || !m_renderedViewsValid)
		return;
	for (EyeSwapchain& eye : m_eyes)
	{
		XrSwapchainImageAcquireInfo acquireInfo{ XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO };
		if (XR_FAILED(xrAcquireSwapchainImage(eye.handle, &acquireInfo, &eye.acquiredIndex)))
			continue;
		eye.acquired = true;
		XrSwapchainImageWaitInfo imageWaitInfo{ XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO };
		imageWaitInfo.timeout = XR_INFINITE_DURATION;
		xrWaitSwapchainImage(eye.handle, &imageWaitInfo);
	}
}

// Where the hands point on what the last frame showed: the flat screen (it floats in the room), or the HUD's panel (it
// moves with the head, so the hands are located from the head). Each shows the whole game screen, so the point on it is
// the point on the screen. The game's mouse goes there outside flight (port_sdl_joystick.cpp)
void OpenXRRenderer::UpdatePointer()
{
	XrPosef panel{};
	XrSpace space = XR_NULL_HANDLE;
	float width = 0.0f;
	float height = 0.0f;
	if (m_frameScreen && m_screenPlaced)
	{
		space = m_localSpace;
		panel = m_screenPose;
		width = kScreenWidth;
		height = kScreenWidth / m_screenAspect;
	}
	else if (m_frameStereo && m_frameHasHud && !DrawHudInCells())
	{
		space = m_viewSpace;
		panel = HudPanelPose();
		width = HudPanelWidth();
		height = width / m_hudAspect;
	}
	// (no panel: only the triggers, so the game sees when they are pulled)

	const int pointerHand = gamepad_vr_pointer_hand();
	gamepad_vr_hit_t hits[GP_VR_HANDS] = {};
	for (int hand = 0; hand < GP_VR_HANDS; hand++)
	{
		const auto controller = hand == GP_VR_LEFT ? OpenXRControllers::LeftHand : OpenXRControllers::RightHand;
		XrPosef aim{};
		hits[hand].trigger = m_controllers.GetTrigger(controller);
		if (space == XR_NULL_HANDLE || !m_controllers.LocateAim(controller, space, m_frameState.predictedDisplayTime, aim))
			continue;
		hits[hand].tracked = true;
		float distance = kBeamFreeLength;
		hits[hand].hit = AimAtPanel(aim, panel, width, height, hits[hand].x, hits[hand].y, distance);
		if (hand == pointerHand)
			PlaceBeam(aim, hits[hand].hit ? distance : kBeamFreeLength, space);
	}
	gamepad_vr_pointer(hits);
}

// This frame's laser beam: a strip from the hand along its aim (its picture's top at the far end), turned about its own
// length to face the head. EndXrFrame puts it over the panel in the same space
void OpenXRRenderer::PlaceBeam(const XrPosef& aim, float length, XrSpace space)
{
	if (!m_beamTried)
	{
		m_beamTried = true;
		if (!CreateBeam())
		{
			Logger->warn("OpenXR: could not create the laser beam's image: the controllers point without a beam");
			if (m_beam.handle != XR_NULL_HANDLE)
				xrDestroySwapchain(m_beam.handle);
			m_beam = EyeSwapchain{};
		}
	}
	if (m_beam.handle == XR_NULL_HANDLE || length <= 0.0f)
		return;

	const Vec3 along = Rotate(aim.orientation, Vec3{ 0.0f, 0.0f, -1.0f });   // the strip's y
	const Vec3 middle{ aim.position.x + along.x * length * 0.5f, aim.position.y + along.y * length * 0.5f,
		aim.position.z + along.z * length * 0.5f };
	// The strip's z: from the beam to the head, square to the beam. The head is the origin of its own space
	Vec3 facing{ -middle.x, -middle.y, -middle.z };
	if (space == m_localSpace)
	{
		if (!m_headPoseValid)
			return;
		facing = Vec3{ facing.x + m_headPose.position.x, facing.y + m_headPose.position.y, facing.z + m_headPose.position.z };
	}
	const float dot = facing.x * along.x + facing.y * along.y + facing.z * along.z;
	facing = Vec3{ facing.x - along.x * dot, facing.y - along.y * dot, facing.z - along.z * dot };
	const float offset = std::sqrt(facing.x * facing.x + facing.y * facing.y + facing.z * facing.z);
	if (offset < 0.01f)
		return;   // the beam goes through the head: there is no side to show
	facing = Vec3{ facing.x / offset, facing.y / offset, facing.z / offset };

	// From the aim (its -z is the beam) to the strip: lay the strip's y along the beam, then turn it about its y until its
	// z is towards the head
	const float half = std::sqrt(0.5f);
	const Vec3 aimUp = Rotate(aim.orientation, Vec3{ 0.0f, 1.0f, 0.0f });
	const Vec3 aimRight = Rotate(aim.orientation, Vec3{ 1.0f, 0.0f, 0.0f });
	const float turn = std::atan2(facing.x * aimRight.x + facing.y * aimRight.y + facing.z * aimRight.z,
		facing.x * aimUp.x + facing.y * aimUp.y + facing.z * aimUp.z);
	const float s = std::sin(turn * 0.5f), c = std::cos(turn * 0.5f);
	// a quarter turn about x (y to -z, z to y), times the turn about y
	const XrQuaternionf strip{ -half * c, half * s, -half * s, half * c };
	const XrQuaternionf& q = aim.orientation;
	m_beamPose.orientation = {
		q.w * strip.x + q.x * strip.w + q.y * strip.z - q.z * strip.y,
		q.w * strip.y - q.x * strip.z + q.y * strip.w + q.z * strip.x,
		q.w * strip.z + q.x * strip.y - q.y * strip.x + q.z * strip.w,
		q.w * strip.w - q.x * strip.x - q.y * strip.y - q.z * strip.z };
	m_beamPose.position = { middle.x, middle.y, middle.z };
	m_beamSize = { kBeamWidth, length };
	m_beamSpace = space;
}

// The laser beam's headset image, written once (the runtime keeps showing the last image released): through a staging
// buffer on a submission of its own, waited for
bool OpenXRRenderer::CreateBeam()
{
	m_beam.width = (int32_t)kBeamImageWidth;
	m_beam.height = (int32_t)kBeamImageHeight;
	if (!CreateSwapchain(m_beam, m_xrFormat))
		return false;

	VkBufferCreateInfo bufferInfo{};
	bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferInfo.size = (VkDeviceSize)kBeamImageWidth * kBeamImageHeight * 4;
	bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	VmaAllocationCreateInfo allocationInfo{};
	allocationInfo.usage = VMA_MEMORY_USAGE_CPU_ONLY;
	allocationInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;
	VkBuffer staging = VK_NULL_HANDLE;
	VmaAllocation stagingAllocation = VK_NULL_HANDLE;
	VmaAllocationInfo stagingInfo{};
	if (vmaCreateBuffer(m_allocator, &bufferInfo, &allocationInfo, &staging, &stagingAllocation, &stagingInfo) != VK_SUCCESS)
		return false;
	if (!stagingInfo.pMappedData)
	{
		vmaDestroyBuffer(m_allocator, staging, stagingAllocation);
		return false;
	}

	// Red, whiter in the middle, premultiplied by its alpha as the HUD's panel is
	const bool blueFirst = m_xrFormat == VK_FORMAT_B8G8R8A8_UNORM || m_xrFormat == VK_FORMAT_B8G8R8A8_SRGB;
	uint8_t* out = static_cast<uint8_t*>(stagingInfo.pMappedData);
	for (uint32_t row = 0; row < kBeamImageHeight; row++)
	{
		const float alongAlpha = 0.45f + 0.45f * (float)row / (float)(kBeamImageHeight - 1);   // the last row is at the hand
		for (uint32_t column = 0; column < kBeamImageWidth; column++, out += 4)
		{
			const float side = std::fabs(((float)column + 0.5f) / (float)kBeamImageWidth * 2.0f - 1.0f);   // 0 middle, 1 edge
			const float alpha = alongAlpha * (1.0f - side * side);
			const float white = 0.1f + 0.5f * (std::max)(0.0f, 1.0f - 2.0f * side);
			out[blueFirst ? 2 : 0] = (uint8_t)(255.0f * alpha);
			out[1] = (uint8_t)(255.0f * alpha * white);
			out[blueFirst ? 0 : 2] = (uint8_t)(255.0f * alpha * white);
			out[3] = (uint8_t)(255.0f * alpha);
		}
	}
	vmaFlushAllocation(m_allocator, stagingAllocation, 0, VK_WHOLE_SIZE);

	bool written = false;
	VkCommandPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	poolInfo.queueFamilyIndex = m_graphicsQueueFamily;
	poolInfo.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
	VkCommandPool pool = VK_NULL_HANDLE;
	XrSwapchainImageAcquireInfo acquireInfo{ XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO };
	if (vkCreateCommandPool(m_device, &poolInfo, nullptr, &pool) == VK_SUCCESS &&
		XR_SUCCEEDED(xrAcquireSwapchainImage(m_beam.handle, &acquireInfo, &m_beam.acquiredIndex)))
	{
		XrSwapchainImageWaitInfo imageWaitInfo{ XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO };
		imageWaitInfo.timeout = XR_INFINITE_DURATION;
		VkCommandBufferAllocateInfo commandBufferInfo{};
		commandBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		commandBufferInfo.commandPool = pool;
		commandBufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		commandBufferInfo.commandBufferCount = 1;
		VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
		if (XR_SUCCEEDED(xrWaitSwapchainImage(m_beam.handle, &imageWaitInfo)) &&
			vkAllocateCommandBuffers(m_device, &commandBufferInfo, &commandBuffer) == VK_SUCCESS)
		{
			const VkImage image = m_beam.images[m_beam.acquiredIndex].image;
			VkCommandBufferBeginInfo begin{};
			begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
			begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
			vkBeginCommandBuffer(commandBuffer, &begin);
			ImageBarrier(commandBuffer, image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
				VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
			VkBufferImageCopy copy{};
			copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
			copy.imageExtent = { kBeamImageWidth, kBeamImageHeight, 1 };
			vkCmdCopyBufferToImage(commandBuffer, staging, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
			ImageBarrier(commandBuffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
				VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
				VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);
			vkEndCommandBuffer(commandBuffer);

			VkSubmitInfo submit{};
			submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
			submit.commandBufferCount = 1;
			submit.pCommandBuffers = &commandBuffer;
			written = vkQueueSubmit(m_graphicsQueue, 1, &submit, VK_NULL_HANDLE) == VK_SUCCESS &&
				vkQueueWaitIdle(m_graphicsQueue) == VK_SUCCESS;
		}
		XrSwapchainImageReleaseInfo releaseInfo{ XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO };
		written = XR_SUCCEEDED(xrReleaseSwapchainImage(m_beam.handle, &releaseInfo)) && written;
	}
	if (pool != VK_NULL_HANDLE)
		vkDestroyCommandPool(m_device, pool, nullptr);
	vmaDestroyBuffer(m_allocator, staging, stagingAllocation);
	return written;
}

// The HUD's panel, in the head's space: straight ahead, hudAngle wide
XrPosef OpenXRRenderer::HudPanelPose() const
{
	XrPosef pose{};
	pose.orientation = { 0.0f, 0.0f, 0.0f, 1.0f };
	pose.position = { 0.0f, 0.0f, -m_hudDistance };
	return pose;
}

float OpenXRRenderer::HudPanelWidth() const
{
	return 2.0f * m_hudDistance * std::tan(m_hudAngle * 3.14159265f / 360.0f);
}

// After the frame's commands are submitted: hand the headset its images (they were copied into in this submission)
void OpenXRRenderer::OnFrameSubmitted()
{
	EndXrFrame(true);
}

// Ends the headset's frame with what this frame copied (the eyes or the flat screen); submit false: nothing (the
// frame stopped before it was submitted)
void OpenXRRenderer::EndXrFrame(bool submit)
{
	for (EyeSwapchain* swapchain : { &m_eyes[0], &m_eyes[1], &m_screen, &m_hud })
	{
		if (!swapchain->acquired)
			continue;
		XrSwapchainImageReleaseInfo releaseInfo{ XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO };
		xrReleaseSwapchainImage(swapchain->handle, &releaseInfo);
		swapchain->acquired = false;
	}
	const bool submitEyes = submit && m_eyesCopied;
	const bool submitScreen = submit && m_screenCopied;
	const bool submitHud = submit && m_hudCopied;
	m_eyesCopied = false;
	m_screenCopied = false;
	m_hudCopied = false;
	if (!m_xrFrameBegun)
		return;

	XrCompositionLayerProjectionView projectionViews[kEyeCount]{};
	XrCompositionLayerProjection layer{ XR_TYPE_COMPOSITION_LAYER_PROJECTION };
	XrCompositionLayerQuad screenLayer{ XR_TYPE_COMPOSITION_LAYER_QUAD };
	XrCompositionLayerQuad hudLayer{ XR_TYPE_COMPOSITION_LAYER_QUAD };
	XrCompositionLayerQuad beamLayer{ XR_TYPE_COMPOSITION_LAYER_QUAD };
	// The eyes (the carpet is drawn into them), then the HUD when it is shown; or the flat screen. The laser beam last
	const XrCompositionLayerBaseHeader* layers[3]{};
	XrSpace panelSpace = XR_NULL_HANDLE;   // the space of the panel shown: the beam must have been placed for it

	XrFrameEndInfo endInfo{ XR_TYPE_FRAME_END_INFO };
	endInfo.displayTime = m_frameState.predictedDisplayTime;
	endInfo.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
	if (submitScreen && m_frameState.shouldRender)
	{
		// Where the screen floats: set once, when the flat frames begin, in front of where the head looks then (its
		// direction and tilt up or down, not its roll), so it is in view wherever the runtime's centre is. It then
		// stays there while the head looks around
		if (!m_screenPlaced)
		{
			m_screenPose = XrPosef{};
			m_screenPose.orientation.w = 1.0f;
			m_screenPose.position = { 0.0f, 0.0f, -kScreenDistance };
			if (m_headPoseValid)
			{
				const Vec3 forward = Rotate(m_headPose.orientation, Vec3{ 0.0f, 0.0f, -1.0f });
				const float yaw = std::atan2(-forward.x, -forward.z);
				const float pitch = std::asin((std::clamp)(forward.y, -1.0f, 1.0f));
				const float sy = std::sin(yaw / 2.0f), cy = std::cos(yaw / 2.0f);
				const float sp = std::sin(pitch / 2.0f), cp = std::cos(pitch / 2.0f);
				m_screenPose.orientation = { cy * sp, sy * cp, -sy * sp, cy * cp };   // the yaw, then the pitch
				m_screenPose.position = {
					m_headPose.position.x + forward.x * kScreenDistance,
					m_headPose.position.y + forward.y * kScreenDistance,
					m_headPose.position.z + forward.z * kScreenDistance };
			}
			m_screenPlaced = true;
		}

		// The flat frame on that screen, its shape the frame's
		screenLayer.space = m_localSpace;
		screenLayer.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
		screenLayer.subImage.swapchain = m_screen.handle;
		screenLayer.subImage.imageRect.offset = { 0, 0 };
		screenLayer.subImage.imageRect.extent = { m_screen.width, m_screen.height };
		screenLayer.subImage.imageArrayIndex = 0;
		screenLayer.pose = m_screenPose;
		screenLayer.size = { kScreenWidth, kScreenWidth / m_screenAspect };
		layers[0] = reinterpret_cast<const XrCompositionLayerBaseHeader*>(&screenLayer);
		endInfo.layerCount = 1;
		endInfo.layers = layers;
		panelSpace = m_localSpace;
	}
	else if (submitEyes && m_frameState.shouldRender && m_renderedViewsValid)
	{
		// The eyes at the pose and field of view they were drawn for, so the runtime can correct for the head since
		for (uint32_t eye = 0; eye < kEyeCount; eye++)
		{
			projectionViews[eye].type = XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW;
			projectionViews[eye].pose = m_renderedViews[eye].pose;
			projectionViews[eye].fov = m_renderedViews[eye].fov;
			projectionViews[eye].subImage.swapchain = m_eyes[eye].handle;
			projectionViews[eye].subImage.imageRect.offset = { 0, 0 };
			projectionViews[eye].subImage.imageRect.extent = { m_eyes[eye].width, m_eyes[eye].height };
			projectionViews[eye].subImage.imageArrayIndex = 0;
		}
		layer.space = m_localSpace;
		layer.viewCount = kEyeCount;
		layer.views = projectionViews;
		layers[0] = reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer);
		endInfo.layerCount = 1;
		endInfo.layers = layers;

		// The HUD over them: a flat panel hudDistance straight ahead of the head (in its own space, so it moves with it),
		// hudAngle wide, its shape the HUD's. The runtime puts it into both eyes, so it is one panel at that distance.
		// Its alpha blends it: drawn on transparent black, its colour is already multiplied by it
		if (submitHud)
		{
			const float width = HudPanelWidth();
			hudLayer.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
			hudLayer.space = m_viewSpace;
			hudLayer.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
			hudLayer.subImage.swapchain = m_hud.handle;
			hudLayer.subImage.imageRect.offset = { 0, 0 };
			hudLayer.subImage.imageRect.extent = { m_hud.width, m_hud.height };
			hudLayer.subImage.imageArrayIndex = 0;
			hudLayer.pose = HudPanelPose();
			hudLayer.size = { width, width / m_hudAspect };
			layers[endInfo.layerCount++] = reinterpret_cast<const XrCompositionLayerBaseHeader*>(&hudLayer);
			panelSpace = m_viewSpace;
		}
	}
	// The laser beam, over everything (layers aren't depth tested, and it ends on the panel)
	if (panelSpace != XR_NULL_HANDLE && m_beamSpace == panelSpace && gamepad_vr_pointer_hand() >= 0)
	{
		beamLayer.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
		beamLayer.space = m_beamSpace;
		beamLayer.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
		beamLayer.subImage.swapchain = m_beam.handle;
		beamLayer.subImage.imageRect.offset = { 0, 0 };
		beamLayer.subImage.imageRect.extent = { m_beam.width, m_beam.height };
		beamLayer.subImage.imageArrayIndex = 0;
		beamLayer.pose = m_beamPose;
		beamLayer.size = m_beamSize;
		layers[endInfo.layerCount++] = reinterpret_cast<const XrCompositionLayerBaseHeader*>(&beamLayer);
	}
	xrEndFrame(m_session, &endInfo);
	m_xrFrameBegun = false;
}

// The head's orientation to the game (Vr.cpp), as yaw, pitch and roll; sends the end of tracking once
void OpenXRRenderer::SendHeadPose(bool active, const XrPosef* pose)
{
	if (!EventDispatcher::I || (!active && !m_headPoseActive))
		return;

	VrHeadPose headPose;
	headPose.active = active && pose;
	if (headPose.active)
	{
		// OpenXR: x right, y up, the view looks along -z
		const Vec3 forward = Rotate(pose->orientation, Vec3{ 0.0f, 0.0f, -1.0f });
		const Vec3 right = Rotate(pose->orientation, Vec3{ 1.0f, 0.0f, 0.0f });
		headPose.yaw = std::atan2(-forward.x, -forward.z);
		headPose.pitch = std::asin((std::clamp)(forward.y, -1.0f, 1.0f));
		headPose.roll = std::asin((std::clamp)(right.y, -1.0f, 1.0f));
		// The runtime maps each eye's image across its field of view, tan(angleLeft) at the left edge to tan(angleRight)
		// at the right: straight ahead (tan 0) is at -tanLeft / (tanRight - tanLeft) of the width
		if (m_viewsValid)
		{
			for (uint32_t eye = 0; eye < kEyeCount; eye++)
			{
				const float tanLeft = std::tan(m_views[eye].fov.angleLeft);
				const float tanRight = std::tan(m_views[eye].fov.angleRight);
				const float tanUp = std::tan(m_views[eye].fov.angleUp);
				const float tanDown = std::tan(m_views[eye].fov.angleDown);
				if (tanRight - tanLeft > 0.0f && tanUp - tanDown > 0.0f)
				{
					headPose.eyeCentreX[eye] = -tanLeft / (tanRight - tanLeft) - 0.5f;
					headPose.eyeFovTan[eye][0] = tanLeft;
					headPose.eyeFovTan[eye][1] = tanRight;
					headPose.eyeFovTan[eye][2] = tanUp;
					headPose.eyeFovTan[eye][3] = tanDown;
				}
			}
		}
	}
	m_headPoseActive = headPose.active;
	EventDispatcher::I->DispatchEvent<VrHeadPose>(EventType::E_VR_HEAD_POSE, headPose);
}

// ── Cells: the eyes into the stereo image ────────────────────────────────────────────────────────────────────
// While the headset runs and the game sends the eyes (1 x 2), the cells go into the stereo image: each the whole frame
// at 1:1, the left eye on the left. One view (the menus...) goes into it the same way as one cell, for the flat screen
VulkanPolygonRenderer::FrameCells OpenXRRenderer::GetFrameCells(const SDL_Rect& srcRect, const SDL_Rect& destRect)
{
	const bool hasFrame = m_sessionRunning && srcRect.w > 0 && srcRect.h > 0;
	m_frameStereo = hasFrame && m_viewRows == 1 && m_viewColumns == (int)kEyeCount;
	m_frameScreen = hasFrame && m_viewRows == 1 && m_viewColumns == 1 && m_screen.handle != XR_NULL_HANDLE;
	if (!m_frameScreen)
		m_screenPlaced = false;   // the next menu goes in front of the head again
	const uint32_t cellCount = m_frameStereo ? kEyeCount : 1;
	if ((m_frameStereo || m_frameScreen) && !EnsureStereoTarget((uint32_t)srcRect.w * cellCount, (uint32_t)srcRect.h))
	{
		Logger->error("OpenXR: could not create the {}x{} stereo image", srcRect.w * cellCount, srcRect.h);
		m_frameStereo = m_frameScreen = false;
	}
	if (!m_frameStereo && !m_frameScreen)
		return VulkanPolygonRenderer::GetFrameCells(srcRect, destRect);
	// The HUD's own image, one eye's size; without it the HUD goes into the eyes (DrawHudInCells)
	if (m_frameStereo && m_hud.handle != XR_NULL_HANDLE && !EnsureHudTarget((uint32_t)srcRect.w, (uint32_t)srcRect.h))
		Logger->error("OpenXR: could not create the {}x{} HUD image", srcRect.w, srcRect.h);

	m_frameSrcRect = srcRect;
	m_frameDestRect = destRect;
	m_frameCells.count = cellCount;
	m_frameCells.rect = SDL_Rect{ 0, 0, (int)m_stereoExtent.width, (int)m_stereoExtent.height };
	m_frameCells.extent = m_stereoExtent;
	return m_frameCells;
}

void OpenXRRenderer::BeginCellsRenderPass(VkCommandBuffer commandBuffer, const VkClearValue& clearColor)
{
	if (!m_frameStereo && !m_frameScreen)
	{
		VulkanPolygonRenderer::BeginCellsRenderPass(commandBuffer, clearColor);
		return;
	}

	VkRenderPassBeginInfo stereoBegin{};
	stereoBegin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	stereoBegin.renderPass = m_stereoRenderPass;
	stereoBegin.framebuffer = m_stereoTarget.framebuffer;
	stereoBegin.renderArea.extent = m_stereoExtent;
	stereoBegin.clearValueCount = 1;
	stereoBegin.pClearValues = &clearColor;
	vkCmdBeginRenderPass(commandBuffer, &stereoBegin, VK_SUBPASS_CONTENTS_INLINE);
}

// The eyes (or the flat frame) into the headset, then the window (EndFrame ends its pass) shows the stereo image as a mirror
void OpenXRRenderer::EndCellsRenderPass(VkCommandBuffer commandBuffer, const VkClearValue& clearColor)
{
	if (!m_frameStereo && !m_frameScreen)
		return;

	vkCmdEndRenderPass(commandBuffer);
	if (m_frameStereo)
	{
		CopyEyesToHeadset(commandBuffer);
		if (HudPanelActive())
			DrawHudPanel(commandBuffer);
	}
	else
		CopyScreenToHeadset(commandBuffer);
	BeginWindowRenderPass(commandBuffer, clearColor);
	DrawMirror(commandBuffer);
	// The HUD left out of the eyes (it is on its own layer in the headset): over each eye of the mirror
	if (m_frameStereo && !DrawHudInCells() && m_frameHasHud)
	{
		const SDL_Rect& area = m_frameDestRect;
		for (uint32_t eye = 0; eye < kEyeCount; eye++)
		{
			const int left = area.x + area.w * (int)eye / (int)kEyeCount;
			const int right = area.x + area.w * (int)(eye + 1) / (int)kEyeCount;
			DrawOverlay(SDL_Rect{ left, area.y, right - left, area.h }, commandBuffer, m_swapchainExtent);
		}
	}
}

// The eyes' frames leave the HUD out while it has its own layer: the panel's image and its target exist
bool OpenXRRenderer::DrawHudInCells() const
{
	return !(m_frameStereo && m_hud.handle != XR_NULL_HANDLE && m_hudExtent.width > 0);
}

bool OpenXRRenderer::HudPanelActive() const
{
	return !DrawHudInCells() && m_frameHasHud && m_xrFrameBegun && m_frameState.shouldRender;
}

// The HUD alone on transparent black (the HUD pipeline blends it: its colour comes out multiplied by its alpha, the alpha
// as it is) into m_hudTarget, then scaled into the panel's headset image
void OpenXRRenderer::DrawHudPanel(VkCommandBuffer commandBuffer)
{
	XrSwapchainImageAcquireInfo acquireInfo{ XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO };
	if (XR_FAILED(xrAcquireSwapchainImage(m_hud.handle, &acquireInfo, &m_hud.acquiredIndex)))
		return;
	m_hud.acquired = true;
	XrSwapchainImageWaitInfo imageWaitInfo{ XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO };
	imageWaitInfo.timeout = XR_INFINITE_DURATION;
	if (XR_FAILED(xrWaitSwapchainImage(m_hud.handle, &imageWaitInfo)))
		return;   // released (not submitted) when the frame ends

	VkClearValue transparent{};
	transparent.color = { { 0.0f, 0.0f, 0.0f, 0.0f } };
	VkRenderPassBeginInfo hudBegin{};
	hudBegin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	hudBegin.renderPass = m_stereoRenderPass;
	hudBegin.framebuffer = m_hudTarget.framebuffer;
	hudBegin.renderArea.extent = m_hudExtent;
	hudBegin.clearValueCount = 1;
	hudBegin.pClearValues = &transparent;
	vkCmdBeginRenderPass(commandBuffer, &hudBegin, VK_SUBPASS_CONTENTS_INLINE);
	DrawOverlay(SDL_Rect{ 0, 0, (int)m_hudExtent.width, (int)m_hudExtent.height }, commandBuffer, m_hudExtent);
	vkCmdEndRenderPass(commandBuffer);

	ImageBarrier(commandBuffer, m_hudTarget.image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
		VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);
	BlitIntoXrImage(commandBuffer, m_hudTarget.image, SDL_Rect{ 0, 0, (int)m_hudExtent.width, (int)m_hudExtent.height },
		m_hud.images[m_hud.acquiredIndex].image, m_hud.width, m_hud.height);

	m_hudAspect = (float)m_hudExtent.width / (float)m_hudExtent.height;
	m_hudCopied = true;
}

// ── The carpet ───────────────────────────────────────────────────────────────────────────────────────────────
// Its pictures as mipmapped textures (with their own sampler and descriptor pool), and the pipeline that draws its
// waving grid (carpet.vert) into the stereo image's render pass. Once, when Init has made the device
bool OpenXRRenderer::CreateCarpetResources()
{
	bool anyPicture = false;
	for (const Carpet& carpet : m_carpets)
		anyPicture = anyPicture || !carpet.pixels.empty();
	if (m_carpetDrop <= 0.0f || !anyPicture)
		return true;   // no carpet wanted, or none of its pictures could be read (SetCarpet said which)

	VkSamplerCreateInfo samplerInfo{};
	samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	samplerInfo.magFilter = VK_FILTER_LINEAR;
	samplerInfo.minFilter = VK_FILTER_LINEAR;
	samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
	samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	samplerInfo.maxLod = VK_LOD_CLAMP_NONE;
	if (vkCreateSampler(m_device, &samplerInfo, nullptr, &m_carpetSampler) != VK_SUCCESS)
		return false;

	VkDescriptorPoolSize poolSize{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, (uint32_t)kCarpetCount };
	VkDescriptorPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	poolInfo.maxSets = (uint32_t)kCarpetCount;
	poolInfo.poolSizeCount = 1;
	poolInfo.pPoolSizes = &poolSize;
	if (vkCreateDescriptorPool(m_device, &poolInfo, nullptr, &m_carpetDescriptorPool) != VK_SUCCESS)
		return false;

	if (!CreateCarpetPipeline())
		return false;

	static const char* const kCarpetNames[kCarpetCount] = { "day", "night", "cave" };
	for (int i = 0; i < kCarpetCount; i++)
	{
		Carpet& carpet = m_carpets[i];
		if (carpet.pixels.empty())
			continue;
		carpet.ready = UploadCarpet(carpet);
		if (carpet.ready)
			Logger->info("OpenXR: {} carpet {}x{}, {} m below the eyes", kCarpetNames[i], carpet.imageWidth, carpet.imageHeight, m_carpetDrop);
		else
			Logger->warn("OpenXR: could not upload the {} carpet's picture", kCarpetNames[i]);
		// On the GPU now (or never): the picture isn't needed again
		carpet.pixels.clear();
		carpet.pixels.shrink_to_fit();
	}
	m_carpetStartTicks = SDL_GetPerformanceCounter();
	return true;
}

// The grid with no vertex buffer (carpet.vert makes it), its picture through the overlay layout (one sampled image),
// blended over the eye: the picture's colour is premultiplied by its alpha. The eye's alpha is kept
bool OpenXRRenderer::CreateCarpetPipeline()
{
	VkPushConstantRange pushRange{ VK_SHADER_STAGE_VERTEX_BIT, 0, (uint32_t)sizeof(CarpetPushConstants) };
	VkPipelineLayoutCreateInfo layoutInfo{};
	layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	layoutInfo.setLayoutCount = 1;
	layoutInfo.pSetLayouts = &m_overlayDescriptorSetLayout;
	layoutInfo.pushConstantRangeCount = 1;
	layoutInfo.pPushConstantRanges = &pushRange;
	if (vkCreatePipelineLayout(m_device, &layoutInfo, nullptr, &m_carpetPipelineLayout) != VK_SUCCESS)
		return false;

	std::vector<char> vertCode;
	std::vector<char> fragCode;
	try
	{
		vertCode = ReadFile(ShaderPath("carpet.vert.spv"));
		fragCode = ReadFile(ShaderPath("carpet.frag.spv"));
	}
	catch (const std::exception& error)
	{
		Logger->warn("OpenXR: {}", error.what());
		return false;
	}
	VkShaderModule vertModule = CreateCarpetShaderModule(m_device, vertCode);
	VkShaderModule fragModule = CreateCarpetShaderModule(m_device, fragCode);
	if (vertModule == VK_NULL_HANDLE || fragModule == VK_NULL_HANDLE)
	{
		vkDestroyShaderModule(m_device, vertModule, nullptr);
		vkDestroyShaderModule(m_device, fragModule, nullptr);
		return false;
	}

	VkPipelineShaderStageCreateInfo stages[2]{};
	stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	stages[0].module = vertModule;
	stages[0].pName = "main";
	stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	stages[1].module = fragModule;
	stages[1].pName = "main";

	VkPipelineVertexInputStateCreateInfo vertexInput{};
	vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

	VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
	inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

	VkPipelineViewportStateCreateInfo viewportState{};
	viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportState.viewportCount = 1;
	viewportState.scissorCount = 1;

	// Both faces: the carpet's underside shows when the head dips below it
	VkPipelineRasterizationStateCreateInfo raster{};
	raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	raster.polygonMode = VK_POLYGON_MODE_FILL;
	raster.cullMode = VK_CULL_MODE_NONE;
	raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	raster.lineWidth = 1.0f;

	VkPipelineMultisampleStateCreateInfo multisample{};
	multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

	VkPipelineColorBlendAttachmentState blendAttachment{};
	blendAttachment.blendEnable = VK_TRUE;
	blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
	blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
	blendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
	blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
	blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	blendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
	blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
		VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

	VkPipelineColorBlendStateCreateInfo blend{};
	blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	blend.attachmentCount = 1;
	blend.pAttachments = &blendAttachment;

	VkPipelineDepthStencilStateCreateInfo depthStencil{};
	depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depthStencil.depthCompareOp = VK_COMPARE_OP_ALWAYS;

	VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
	VkPipelineDynamicStateCreateInfo dynamicState{};
	dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamicState.dynamicStateCount = 2;
	dynamicState.pDynamicStates = dynamicStates;

	VkGraphicsPipelineCreateInfo pipelineInfo{};
	pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	pipelineInfo.stageCount = 2;
	pipelineInfo.pStages = stages;
	pipelineInfo.pVertexInputState = &vertexInput;
	pipelineInfo.pInputAssemblyState = &inputAssembly;
	pipelineInfo.pViewportState = &viewportState;
	pipelineInfo.pRasterizationState = &raster;
	pipelineInfo.pMultisampleState = &multisample;
	pipelineInfo.pDepthStencilState = &depthStencil;
	pipelineInfo.pColorBlendState = &blend;
	pipelineInfo.pDynamicState = &dynamicState;
	pipelineInfo.layout = m_carpetPipelineLayout;
	pipelineInfo.renderPass = m_stereoRenderPass;
	pipelineInfo.subpass = 0;
	const VkResult result = vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_carpetPipeline);

	vkDestroyShaderModule(m_device, vertModule, nullptr);
	vkDestroyShaderModule(m_device, fragModule, nullptr);
	return result == VK_SUCCESS;
}

// A carpet's picture (RGBA, read by SetCarpet) into its texture: premultiplied by its alpha (so its see-through edges
// filter cleanly), through a staging buffer, then each mip level scaled down from the one before. On a submission of
// its own, waited for
bool OpenXRRenderer::UploadCarpet(Carpet& carpet)
{
	const uint32_t width = carpet.imageWidth;
	const uint32_t height = carpet.imageHeight;
	uint32_t mipLevels = 1;
	for (uint32_t size = (std::max)(width, height); size > 1; size >>= 1)
		mipLevels++;

	VkImageCreateInfo imageInfo{};
	imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	imageInfo.imageType = VK_IMAGE_TYPE_2D;
	imageInfo.format = VK_FORMAT_R8G8B8A8_UNORM;   // the picture's colours go into the eyes as they are (as the game's)
	imageInfo.extent = { width, height, 1 };
	imageInfo.mipLevels = mipLevels;
	imageInfo.arrayLayers = 1;
	imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
	imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
	imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
	imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VmaAllocationCreateInfo imageAllocationInfo{};
	imageAllocationInfo.usage = VMA_MEMORY_USAGE_GPU_ONLY;
	if (vmaCreateImage(m_allocator, &imageInfo, &imageAllocationInfo, &carpet.image, &carpet.allocation, nullptr) != VK_SUCCESS)
	{
		carpet.image = VK_NULL_HANDLE;
		carpet.allocation = VK_NULL_HANDLE;
		return false;
	}

	VkImageViewCreateInfo viewInfo{};
	viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	viewInfo.image = carpet.image;
	viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
	viewInfo.format = imageInfo.format;
	viewInfo.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, mipLevels, 0, 1 };
	if (vkCreateImageView(m_device, &viewInfo, nullptr, &carpet.view) != VK_SUCCESS)
	{
		carpet.view = VK_NULL_HANDLE;
		return false;
	}

	VkDescriptorSetAllocateInfo setInfo{};
	setInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	setInfo.descriptorPool = m_carpetDescriptorPool;
	setInfo.descriptorSetCount = 1;
	setInfo.pSetLayouts = &m_overlayDescriptorSetLayout;
	if (vkAllocateDescriptorSets(m_device, &setInfo, &carpet.descriptorSet) != VK_SUCCESS)
	{
		carpet.descriptorSet = VK_NULL_HANDLE;
		return false;
	}
	VkDescriptorImageInfo descriptorImage{ m_carpetSampler, carpet.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
	VkWriteDescriptorSet write{};
	write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	write.dstSet = carpet.descriptorSet;
	write.dstBinding = 0;
	write.descriptorCount = 1;
	write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	write.pImageInfo = &descriptorImage;
	vkUpdateDescriptorSets(m_device, 1, &write, 0, nullptr);

	// The picture, premultiplied, into a staging buffer
	const size_t pixelCount = (size_t)width * height;
	VkBufferCreateInfo bufferInfo{};
	bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferInfo.size = (VkDeviceSize)pixelCount * 4;
	bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	VmaAllocationCreateInfo stagingAllocationInfo{};
	stagingAllocationInfo.usage = VMA_MEMORY_USAGE_CPU_ONLY;
	stagingAllocationInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;
	VkBuffer staging = VK_NULL_HANDLE;
	VmaAllocation stagingAllocation = VK_NULL_HANDLE;
	VmaAllocationInfo stagingInfo{};
	if (vmaCreateBuffer(m_allocator, &bufferInfo, &stagingAllocationInfo, &staging, &stagingAllocation, &stagingInfo) != VK_SUCCESS ||
		!stagingInfo.pMappedData)
	{
		if (staging != VK_NULL_HANDLE)
			vmaDestroyBuffer(m_allocator, staging, stagingAllocation);
		return false;
	}
	uint8_t* out = static_cast<uint8_t*>(stagingInfo.pMappedData);
	for (size_t i = 0; i < pixelCount; i++)
	{
		const uint8_t* in = &carpet.pixels[i * 4];
		const uint32_t alpha = in[3];
		out[i * 4 + 0] = (uint8_t)((in[0] * alpha + 127) / 255);
		out[i * 4 + 1] = (uint8_t)((in[1] * alpha + 127) / 255);
		out[i * 4 + 2] = (uint8_t)((in[2] * alpha + 127) / 255);
		out[i * 4 + 3] = (uint8_t)alpha;
	}
	vmaFlushAllocation(m_allocator, stagingAllocation, 0, VK_WHOLE_SIZE);

	VkCommandPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	poolInfo.queueFamilyIndex = m_graphicsQueueFamily;
	poolInfo.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
	VkCommandPool pool = VK_NULL_HANDLE;
	bool written = false;
	if (vkCreateCommandPool(m_device, &poolInfo, nullptr, &pool) == VK_SUCCESS)
	{
		VkCommandBufferAllocateInfo commandBufferInfo{};
		commandBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		commandBufferInfo.commandPool = pool;
		commandBufferInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		commandBufferInfo.commandBufferCount = 1;
		VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
		if (vkAllocateCommandBuffers(m_device, &commandBufferInfo, &commandBuffer) == VK_SUCCESS)
		{
			VkCommandBufferBeginInfo begin{};
			begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
			begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
			vkBeginCommandBuffer(commandBuffer, &begin);

			// Mip levels [first, first + count) from one layout to another
			const auto mipBarrier = [&](uint32_t first, uint32_t count, VkImageLayout oldLayout, VkImageLayout newLayout,
				VkPipelineStageFlags srcStage, VkAccessFlags srcAccess, VkPipelineStageFlags dstStage, VkAccessFlags dstAccess)
			{
				VkImageMemoryBarrier barrier{};
				barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
				barrier.oldLayout = oldLayout;
				barrier.newLayout = newLayout;
				barrier.srcAccessMask = srcAccess;
				barrier.dstAccessMask = dstAccess;
				barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
				barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
				barrier.image = carpet.image;
				barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, first, count, 0, 1 };
				vkCmdPipelineBarrier(commandBuffer, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
			};

			mipBarrier(0, mipLevels, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
				VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
			VkBufferImageCopy copy{};
			copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
			copy.imageExtent = { width, height, 1 };
			vkCmdCopyBufferToImage(commandBuffer, staging, carpet.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);

			// Each level from the one before, then the one before is done
			int32_t levelWidth = (int32_t)width;
			int32_t levelHeight = (int32_t)height;
			for (uint32_t level = 1; level < mipLevels; level++)
			{
				mipBarrier(level - 1, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
					VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);
				const int32_t nextWidth = (std::max)(levelWidth / 2, 1);
				const int32_t nextHeight = (std::max)(levelHeight / 2, 1);
				VkImageBlit blit{};
				blit.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level - 1, 0, 1 };
				blit.srcOffsets[1] = { levelWidth, levelHeight, 1 };
				blit.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1 };
				blit.dstOffsets[1] = { nextWidth, nextHeight, 1 };
				vkCmdBlitImage(commandBuffer, carpet.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
					carpet.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
				mipBarrier(level - 1, 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
					VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
				levelWidth = nextWidth;
				levelHeight = nextHeight;
			}
			// The last level was only written to
			mipBarrier(mipLevels - 1, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
				VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
			vkEndCommandBuffer(commandBuffer);

			VkSubmitInfo submit{};
			submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
			submit.commandBufferCount = 1;
			submit.pCommandBuffers = &commandBuffer;
			written = vkQueueSubmit(m_graphicsQueue, 1, &submit, VK_NULL_HANDLE) == VK_SUCCESS &&
				vkQueueWaitIdle(m_graphicsQueue) == VK_SUCCESS;
		}
		vkDestroyCommandPool(m_device, pool, nullptr);
	}
	vmaDestroyBuffer(m_allocator, staging, stagingAllocation);
	return written;
}

// The GPU is no longer using them (Shutdown waits for it; CreateExtraResources hasn't drawn yet)
void OpenXRRenderer::DestroyCarpetResources()
{
	if (m_device == VK_NULL_HANDLE)
		return;
	for (Carpet& carpet : m_carpets)
	{
		if (carpet.view != VK_NULL_HANDLE)
			vkDestroyImageView(m_device, carpet.view, nullptr);
		if (carpet.image != VK_NULL_HANDLE)
			vmaDestroyImage(m_allocator, carpet.image, carpet.allocation);
		carpet.view = VK_NULL_HANDLE;
		carpet.image = VK_NULL_HANDLE;
		carpet.allocation = VK_NULL_HANDLE;
		carpet.descriptorSet = VK_NULL_HANDLE;   // freed with the pool
		carpet.ready = false;
	}
	if (m_carpetDescriptorPool != VK_NULL_HANDLE)
		vkDestroyDescriptorPool(m_device, m_carpetDescriptorPool, nullptr);
	if (m_carpetPipeline != VK_NULL_HANDLE)
		vkDestroyPipeline(m_device, m_carpetPipeline, nullptr);
	if (m_carpetPipelineLayout != VK_NULL_HANDLE)
		vkDestroyPipelineLayout(m_device, m_carpetPipelineLayout, nullptr);
	if (m_carpetSampler != VK_NULL_HANDLE)
		vkDestroySampler(m_device, m_carpetSampler, nullptr);
	m_carpetDescriptorPool = VK_NULL_HANDLE;
	m_carpetPipeline = VK_NULL_HANDLE;
	m_carpetPipelineLayout = VK_NULL_HANDLE;
	m_carpetSampler = VK_NULL_HANDLE;
}

// The cell's view, then (in the headset's eyes) the carpet over it: before the HUD, which goes over both
void OpenXRRenderer::DrawCellViews(VkCommandBuffer commandBuffer, size_t cell, size_t view)
{
	VulkanPolygonRenderer::DrawCellViews(commandBuffer, cell, view);
	if (m_frameStereo && cell < kEyeCount)
		DrawCarpet(commandBuffer, (uint32_t)cell);
}

// The carpet into an eye's cell, from the pose and field of view the eye was drawn for (the ones the runtime is given
// with it). It lies carpetHeight below where the eyes were when the session started (the local space, the game's
// straight ahead), so it stays put while the head looks around, and the world turns around it as the carpet steers.
// Over the game's view with no depth test: nothing in the world is between the eyes and it
void OpenXRRenderer::DrawCarpet(VkCommandBuffer commandBuffer, uint32_t eye)
{
	if (m_carpetPipeline == VK_NULL_HANDLE || !m_renderedViewsValid || m_carpetDrop <= 0.0f)
		return;
	// The level type's carpet; if its picture is missing, the first one there is
	const Carpet* carpet = nullptr;
	if (m_carpetLevelType >= 0 && m_carpetLevelType < kCarpetCount && m_carpets[m_carpetLevelType].ready)
		carpet = &m_carpets[m_carpetLevelType];
	for (int i = 0; i < kCarpetCount && !carpet; i++)
		if (m_carpets[i].ready)
			carpet = &m_carpets[i];
	if (!carpet)
		return;

	// The whole cell: it is all of the eye's image, across the eye's field of view (CopyEyesToHeadset)
	const SDL_Rect cellRect = GetCellRect(eye, m_frameCells, m_frameSrcRect);
	if (cellRect.w <= 0 || cellRect.h <= 0)
		return;
	const VkViewport viewport{ (float)cellRect.x, (float)cellRect.y, (float)cellRect.w, (float)cellRect.h, 0.0f, 1.0f };
	const VkRect2D scissor{ { cellRect.x, cellRect.y }, { (uint32_t)cellRect.w, (uint32_t)cellRect.h } };
	vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
	vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

	CarpetPushConstants constants{};
	EyeViewProjection(m_renderedViews[eye], constants.viewProjection);
	constants.carpet[0] = kCarpetLength;
	constants.carpet[1] = kCarpetWidth;
	constants.carpet[2] = m_carpetDrop;
	constants.carpet[3] = kCarpetForward;
	// Seconds since it began waving, kept small for the shader's float precision (it jumps once an hour)
	const double seconds = (double)(SDL_GetPerformanceCounter() - m_carpetStartTicks) / (double)SDL_GetPerformanceFrequency();
	constants.wave[0] = (float)std::fmod(seconds, 3600.0);
	constants.wave[1] = kCarpetWaveHeight;

	vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_carpetPipeline);
	vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_carpetPipelineLayout, 0, 1,
		&carpet->descriptorSet, 0, nullptr);
	vkCmdPushConstants(commandBuffer, m_carpetPipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(constants), &constants);
	vkCmdDraw(commandBuffer, kCarpetVertexCount, 1, 0, 0);
}

void OpenXRRenderer::CopyEyesToHeadset(VkCommandBuffer commandBuffer)
{
	if (!m_xrFrameBegun || !m_eyes[0].acquired || !m_eyes[1].acquired)
		return;

	// The stereo image, as its render pass left it, to read from
	ImageBarrier(commandBuffer, m_stereoTarget.image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
		VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);

	// Each eye's cell scaled into the headset's image
	for (uint32_t eye = 0; eye < kEyeCount; eye++)
	{
		const EyeSwapchain& swapchain = m_eyes[eye];
		BlitIntoXrImage(commandBuffer, m_stereoTarget.image, GetCellRect(eye, m_frameCells, m_frameSrcRect),
			swapchain.images[swapchain.acquiredIndex].image, swapchain.width, swapchain.height);
	}

	// Back for the mirror
	ImageBarrier(commandBuffer, m_stereoTarget.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
		VK_PIPELINE_STAGE_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
	m_eyesCopied = true;
}

// The flat frame (its one cell, the whole stereo image) into the screen's image
void OpenXRRenderer::CopyScreenToHeadset(VkCommandBuffer commandBuffer)
{
	if (!m_xrFrameBegun || !m_frameState.shouldRender || m_screen.handle == XR_NULL_HANDLE)
		return;

	XrSwapchainImageAcquireInfo acquireInfo{ XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO };
	if (XR_FAILED(xrAcquireSwapchainImage(m_screen.handle, &acquireInfo, &m_screen.acquiredIndex)))
		return;
	m_screen.acquired = true;
	XrSwapchainImageWaitInfo imageWaitInfo{ XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO };
	imageWaitInfo.timeout = XR_INFINITE_DURATION;
	if (XR_FAILED(xrWaitSwapchainImage(m_screen.handle, &imageWaitInfo)))
		return;   // released (not submitted) when the frame ends

	ImageBarrier(commandBuffer, m_stereoTarget.image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
		VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);
	const SDL_Rect whole{ 0, 0, (int)m_stereoExtent.width, (int)m_stereoExtent.height };
	BlitIntoXrImage(commandBuffer, m_stereoTarget.image, whole,
		m_screen.images[m_screen.acquiredIndex].image, m_screen.width, m_screen.height);
	ImageBarrier(commandBuffer, m_stereoTarget.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
		VK_PIPELINE_STAGE_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);

	m_screenAspect = (float)m_stereoExtent.width / (float)m_stereoExtent.height;
	m_screenCopied = true;
}

// The stereo image (both eyes side by side) in the window, where the frame would be
void OpenXRRenderer::DrawMirror(VkCommandBuffer commandBuffer)
{
	const SDL_Rect& area = m_frameDestRect;
	const int x0 = (std::max)(area.x, 0);
	const int y0 = (std::max)(area.y, 0);
	const int x1 = (std::min)(area.x + area.w, (int)m_swapchainExtent.width);
	const int y1 = (std::min)(area.y + area.h, (int)m_swapchainExtent.height);
	if (area.w <= 0 || area.h <= 0 || x1 <= x0 || y1 <= y0)
		return;

	VkViewport viewport{ (float)area.x, (float)area.y, (float)area.w, (float)area.h, 0.0f, 1.0f };
	VkRect2D scissor{ { x0, y0 }, { (uint32_t)(x1 - x0), (uint32_t)(y1 - y0) } };
	vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
	vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
	vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_viewPortBlitPipeline);
	vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_overlayPipelineLayout, 0, 1,
		&m_stereoTarget.descriptorSet, 0, nullptr);
	vkCmdDraw(commandBuffer, 3, 1, 0, 0);
}
