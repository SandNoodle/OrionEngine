#pragma once

#if defined(ORION_GRAPHICS_VULKAN)

#include "OrionEngine.h"

#include "Core/Standard/Containers/Vector.h"

// NOTE: Theses includes are order-dependent - do NOT touch carelessly!
// clang-format off
#include "volk.h"
#include "vk_mem_alloc.h"
// clang-format on

namespace Orion::Engine::Platform::Graphics::Vulkan
{
	/// @brief Represents thin-abstraction over common Vulkan swapchain structures.
	struct SwapchainVk
	{
		VkSwapchainKHR swapchain{ VK_NULL_HANDLE };
		Vector<VkImage> swapchain_images{};
		Vector<VkImageView> swapchain_image_views{};
	};

	/// @brief TODO
	class RenderDeviceVk
	{
		private:
		VkInstance _instance{ VK_NULL_HANDLE };
		VkPhysicalDevice _physical_device{ VK_NULL_HANDLE };
		VkDevice _logical_device{ VK_NULL_HANDLE };
		VmaAllocator _vma_allocator{ VK_NULL_HANDLE };

		VkQueue _queue_graphics{ VK_NULL_HANDLE };
		VkQueue _queue_compute{ VK_NULL_HANDLE };
		VkQueue _queue_transfer{ VK_NULL_HANDLE };
		UInt32 _queue_graphics_index{ 0UL };
		UInt32 _queue_compute_index{ 0UL };
		UInt32 _queue_transfer_index{ 0UL };

		VkSurfaceKHR _surface{ VK_NULL_HANDLE };
		SwapchainVk _swapchain{};

		public:
		RenderDeviceVk() noexcept                      = default;
		RenderDeviceVk(const RenderDeviceVk&) noexcept = delete;
		RenderDeviceVk(RenderDeviceVk&&) noexcept      = delete;
		~RenderDeviceVk() noexcept                     = default;

		RenderDeviceVk& operator=(const RenderDeviceVk&) noexcept = delete;
		RenderDeviceVk& operator=(RenderDeviceVk&&) noexcept      = delete;

		/// @brief Initializes the render device and prepares it for further use.
		/// @warning Must be called exactly once!
		[[nodiscard]] Bool8 Initialize() noexcept;

		/// @brief Shutdowns the render device.
		/// @warning Must be called exactly once!
		[[nodiscard]] Bool8 Shutdown() noexcept;
	};
}  // namespace Orion::Engine::Platform::Graphics::Vulkan

#endif  // ORION_GRAPHICS_VULKAN
