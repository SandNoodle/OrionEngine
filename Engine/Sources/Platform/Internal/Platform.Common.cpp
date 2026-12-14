#include "Platform/Platform.h"

#include "Core/Assert.h"
#include "Core/Log/Logger.h"
#include "Core/Standard/Utility/MoveAndForward.h"

ORION_IGNORE_ALL_WARNINGS_BEGIN

#if defined(ORION_GRAPHICS_NONE)
using WindowHandle = void*;

#else

#if defined(ORION_GRAPHICS_VULKAN)
#define GLFW_INCLUDE_VULKAN
#endif

#include "GLFW/glfw3.h"

using WindowHandle = GLFWwindow*;
#endif

ORION_IGNORE_ALL_WARNINGS_END

namespace Orion::Engine::Platform
{
	struct PlatformWindow
	{
		Bool8 is_initialized{ false };
		PlatformWindowConfig config{};
		WindowHandle handle{ nullptr };
	} k_platform_window;

#if defined(ORION_GRAPHICS_NONE)
	PlatformWindowHandle WindowCreate(PlatformWindowConfig config) noexcept
	{
		// NOTE: For simplicity, only one window may be present at the same time.
		if (k_platform_window.is_initialized) {
			ORION_LOG_ERROR("[Platform] Failed to create a Window, because it was already initialized.");
			return nullptr;
		}
		k_platform_window.config         = Move(config);
		k_platform_window.handle         = nullptr;
		k_platform_window.is_initialized = true;
		return &k_platform_window;
	}

	void WindowDestroy(PlatformWindowHandle window) noexcept
	{
		if (window && window->is_initialized) {
			window->handle         = nullptr;
			window->is_initialized = false;
		}
	}

#else
	[[nodiscard]] static constexpr CString SanitizedWindowTitle(const String& name) noexcept
	{
		ORION_ASSERT_DEBUG(name.Size() > 0);

		static String buffer{};
		buffer.Clear();
		buffer.Reserve(name.Size() + 1);
		buffer.AppendRange(name.begin(), name.end());
		buffer.Append('\0');  // Null terminator.
		return reinterpret_cast<CString>(buffer.Data());
	}

	PlatformWindowHandle WindowCreate(PlatformWindowConfig config) noexcept
	{
		// NOTE: For simplicity, only one window may be present at the same time.
		if (k_platform_window.is_initialized) {
			ORION_LOG_ERROR("[Platform] Failed to create a Window, because it was already initialized.");
			return nullptr;
		}

		// 1. Initialize GLFW.
		if (!glfwInit()) {
			ORION_LOG_ERROR("[Platform] Failed to create a Window, because GLFW failed to initialize.");
			return nullptr;
		}

		// 2. Setup creation window hints.
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		glfwWindowHint(GLFW_VISIBLE, config.is_visible ? GLFW_TRUE : GLFW_FALSE);
		glfwWindowHint(GLFW_RESIZABLE, config.is_resizable ? GLFW_TRUE : GLFW_FALSE);
		glfwWindowHint(GLFW_CENTER_CURSOR, GLFW_TRUE);
		glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

		// 3. Create a window.
		CString window_name      = SanitizedWindowTitle(config.title);
		k_platform_window.handle = glfwCreateWindow(config.width, config.height, window_name, nullptr, nullptr);
		if (!k_platform_window.handle) [[unlikely]] {
			ORION_LOG_ERROR("[Platform] Failed to create a Window, because GLFW failed to create a window.");
			return nullptr;
		}

		// 4. Finish initialization.
		k_platform_window.config         = Move(config);
		k_platform_window.is_initialized = true;
		return &k_platform_window;
	}

	void WindowDestroy(PlatformWindowHandle window) noexcept
	{
		if (window && window->is_initialized) {
			glfwDestroyWindow(window->handle);
			glfwTerminate();
			window->handle         = nullptr;
			window->is_initialized = false;
		}
	}
#endif

	PlatformWindowNativeHandle WindowNativeHandle(PlatformWindowHandle window) noexcept
	{
		return (window && window->is_initialized) ? window->handle : nullptr;
	}

#if defined(ORION_GRAPHICS_VULKAN)
	namespace Internal::Vulkan
	{
		Vector<CString> RequiredInstanceExtensionsForPlatform() noexcept
		{
			UInt32 extensions_count = 0UL;
			CString* extensions     = glfwGetRequiredInstanceExtensions(&extensions_count);

			Vector<CString> required_extensions{};
			required_extensions.Reserve(extensions_count);

			for (USize index = 0; index < extensions_count; ++index) {
				CString extension = extensions[index];
				ORION_ASSERT_DEBUG_SLOW(extension);
				required_extensions.Add(extension);
			}

			return required_extensions;
		}

		VulkanSurfaceHandle CreateWindowSurface(VulkanInstanceHandle instance_handle,
		                                        PlatformWindowNativeHandle native_handle) noexcept
		{
			ORION_ASSERT(instance_handle != VK_NULL_HANDLE,
			             "[Vulkan] Failed to create VkSurfaceKHR, because VkInstance was invalid (VK_NULL_HANDLE).");
			ORION_ASSERT(native_handle != VK_NULL_HANDLE,
			             "[Vulkan] Failed to create VkSurfaceKHR, because GLFWwindow was invalid (nullptr).");

			VkInstance instance        = static_cast<VkInstance>(instance_handle);
			WindowHandle window_handle = static_cast<WindowHandle>(native_handle);
			VkSurfaceKHR surface       = VK_NULL_HANDLE;
			if (VkResult result = glfwCreateWindowSurface(instance, window_handle, nullptr, &surface);
			    result != VK_SUCCESS) {
				ORION_LOG_ERROR(
					"[Vulkan] Failed to create VkSurfaceKHR, because call to glfwCreateWindowSurface has failed.");
				return VK_NULL_HANDLE;
			}
			return surface;
		}
	}  // namespace Internal::Vulkan
#endif
}  // namespace Orion::Engine::Platform
