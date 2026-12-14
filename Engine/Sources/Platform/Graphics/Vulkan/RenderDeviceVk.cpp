#if defined(ORION_GRAPHICS_VULKAN)
#include "Platform/Graphics/Vulkan/RenderDeviceVk.h"

#include "Core/Log/Logger.h"
#include "Core/Standard/Containers/Array.h"
#include "Core/Standard/Containers/Optional.h"
#include "Core/Standard/Containers/Span.h"
#include "Core/Standard/Math/Limits.h"

ORION_IGNORE_ALL_WARNINGS_BEGIN

#define VOLK_IMPLEMENTATION
#include "volk.h"

#define VMA_IMPLEMENTATION
#include "vk_mem_alloc.h"

#define GLFW_INCLUDE_VULKAN
#include "GLFW/glfw3.h"

ORION_IGNORE_ALL_WARNINGS_END

namespace Orion::Engine::Platform::Graphics::Vulkan
{
	static constexpr UInt32 k_vulkan_api_version  = VK_API_VERSION_1_3;
	static constexpr UInt32 k_invalid_queue_index = NumericLimits<UInt32>::Max();

	// TODO(SandnNoodle): Move out.
	/// @brief TODO
	enum class VSyncMode : UInt8
	{
		/// @brief TODO
		Off,

		/// @brief TODO
		Adaptive,

		/// @brief TODO
		On,
	};

	struct VkQueueData
	{
		Vector<VkDeviceQueueCreateInfo> queue_create_infos{};
		Vector<Float32> queue_priorities{};
		UInt32 queue_graphics_index = k_invalid_queue_index;
		UInt32 queue_compute_index  = k_invalid_queue_index;
		UInt32 queue_transfer_index = k_invalid_queue_index;
	};

	/// @brief TODO
	[[nodiscard]] static constexpr ReadonlySpan<VkPresentModeKHR> GetPreferredPresentModes(VSyncMode mode) noexcept
	{
		if (mode == VSyncMode::Off) {
			static Array k_present_modes = {
				VK_PRESENT_MODE_IMMEDIATE_KHR,
				VK_PRESENT_MODE_MAILBOX_KHR,
				VK_PRESENT_MODE_FIFO_RELAXED_KHR,
			};
			return ReadonlySpan<VkPresentModeKHR>(k_present_modes);
		}

		if (mode == VSyncMode::Adaptive) {
			static Array k_present_modes = {
				VK_PRESENT_MODE_MAILBOX_KHR,
				VK_PRESENT_MODE_FIFO_RELAXED_KHR,
			};
			return ReadonlySpan<VkPresentModeKHR>(k_present_modes);
		}

		if (mode == VSyncMode::On) {
			static Array k_present_modes = {
				VK_PRESENT_MODE_FIFO_KHR,
			};
			return ReadonlySpan<VkPresentModeKHR>(k_present_modes);
		}

		ORION_NOT_IMPLEMENTED("unhandled VSyncMode case");
	}

	/// @brief Returns the stringified name of the VkResult.
	/// @param [IN, REQUIRED] result VkResult to be stringified.
	[[nodiscard]] static constexpr StringView VulkanResultName(VkResult result) noexcept;

	enum class VulkanQueryCheckType : UInt8
	{
		CheckWithCount,
		CheckWithoutCount,

		Default = CheckWithCount,
	};

	/// @brief Verifies if call to the Vulkan's queryable function was successful.
	/// @param [IN, REQUIRED] result Result returned by the query function.
	/// @param [IN, REQUIRED] count Count of elements returned by the query function.
	/// @return Returns true if \p result is one of VK_SUCCESS or VK_INCOMPLETE and count > 0;
	template <VulkanQueryCheckType CheckType = VulkanQueryCheckType::Default>
	[[nodiscard]] static constexpr Bool8 IsVulkanQueryCallSuccessful(VkResult result, UInt32 count) noexcept
	{
		if constexpr (CheckType == VulkanQueryCheckType::CheckWithCount) {
			if (count == 0) {
				return false;
			}
		}
		return result == VK_SUCCESS || result == VK_INCOMPLETE;
	}

	[[nodiscard]] static constexpr VkInstance CreateVulkanInstance() noexcept
	{
		if (!glfwInit()) {
			ORION_LOG_ERROR("[Vulkan] Failed to create VkInstance, because GLFW failed to initialize.");
			return VK_NULL_HANDLE;
		}

		if (volkInitialize() != VK_SUCCESS) {
			ORION_LOG_ERROR("[Vulkan] Failed to create VkInstance, because Volk failed to initialize.");
			return VK_NULL_HANDLE;
		}

		// TODO(SandNoodle): Make pApplicationName and pApplicationVersion configurable.
		VkApplicationInfo application_info{
			.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO,
			.pNext              = nullptr,
			.pApplicationName   = "Orion Engine: Editor",
			.applicationVersion = VK_MAKE_API_VERSION(0, 1, 0, 0),
			.pEngineName        = ORION_ENGINE_NAME,
			.engineVersion      = VK_MAKE_API_VERSION(
				0, ORION_ENGINE_VERSION_MAJOR, ORION_ENGINE_VERSION_MINOR, ORION_ENGINE_VERSION_PATCH),
			.apiVersion = k_vulkan_api_version,
		};

		UInt32 required_extension_count = 0;
		CString* required_extensions    = glfwGetRequiredInstanceExtensions(&required_extension_count);

		static constexpr Array k_validation_layer_names = { "VK_LAYER_KHRONOS_validation" };

		VkInstanceCreateInfo instance_create_info{
			.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
			.pNext                   = nullptr,
			.flags                   = 0,
			.pApplicationInfo        = &application_info,
			.enabledLayerCount       = k_validation_layer_names.Size(),
			.ppEnabledLayerNames     = k_validation_layer_names.Data(),
			.enabledExtensionCount   = required_extension_count,
			.ppEnabledExtensionNames = required_extensions,
		};
		VkInstance instance = VK_NULL_HANDLE;
		if (VkResult result = vkCreateInstance(&instance_create_info, nullptr, &instance); result != VK_SUCCESS) {
			ORION_LOG_ERROR("[Vulkan] Failed to create VkInstance, because call to vkCreateInstance has failed ({}).",
			                VulkanResultName(result));
			return VK_NULL_HANDLE;
		}
		volkLoadInstance(instance);
		return instance;
	}

	[[nodiscard]] static constexpr VkPhysicalDevice SelectPhysicalDevice(VkInstance instance) noexcept
	{
		ORION_ASSERT(instance != VK_NULL_HANDLE,
		             "[Vulkan] Failed to select a VkPhysicalDevice, because VkInstance was invalid (VK_NULL_HANDLE).");

		// 1. Acquire the list of physical devices present in the system.
		UInt32 physical_devices_count = 0;
		VkResult result               = vkEnumeratePhysicalDevices(instance, &physical_devices_count, nullptr);
		if (!IsVulkanQueryCallSuccessful(result, physical_devices_count)) {
			ORION_LOG_ERROR(
				"[Vulkan] Failed to acquire the count of VkPhysicalDevices(s) supported by the platform, because call "
				"to vkEnumeratePhysicalDevices has failed (result={}, count={}).",
				VulkanResultName(result),
				physical_devices_count);
			return VK_NULL_HANDLE;
		}

		Vector<VkPhysicalDevice> physical_devices{};
		physical_devices.AddZeroed(physical_devices_count);
		result = vkEnumeratePhysicalDevices(instance, &physical_devices_count, physical_devices.Data());
		if (!IsVulkanQueryCallSuccessful(result, physical_devices_count)) {
			ORION_LOG_ERROR(
				"[Vulkan] Failed to acquire VkPhysicalDevices(s) supported by the platform, because call to "
				"vkEnumeratePhysicalDevices has failed (result={}, count={}).",
				VulkanResultName(result),
				physical_devices_count);
			return VK_NULL_HANDLE;
		}

		// 2. Gather information about each Physical Device.
		struct PhysicalDeviceInfo
		{
			UInt32 original_index;
			VkPhysicalDevice device;
			VkPhysicalDeviceProperties physical_device_properties;
		};
		Vector<PhysicalDeviceInfo> physical_device_infos{};
		physical_device_infos.Reserve(physical_devices_count);
		for (UInt32 index = 0; index < physical_devices_count; ++index) {
			VkPhysicalDeviceProperties physical_device_properties{};
			vkGetPhysicalDeviceProperties(physical_devices[index], &physical_device_properties);
			physical_device_infos.AddConstruct(index, physical_devices[index], physical_device_properties);
		}

		// 3. Score each physical device, with better candidates at the front.
		physical_device_infos.Sort([](const PhysicalDeviceInfo& lhs, const PhysicalDeviceInfo& rhs) {
			// Preserve order of devices of the same type.
			if (lhs.physical_device_properties.deviceType == rhs.physical_device_properties.deviceType) {
				return lhs.original_index < rhs.original_index;
			}

			// Prefer (in order): Discrete GPUs > Integrated GPUs > CPUs.
			return lhs.physical_device_properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU
			    || lhs.physical_device_properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU;
		});

		// 4. Select the final candidate.
		PhysicalDeviceInfo* best_candidate = &physical_device_infos[0];
		ORION_ASSERT_DEBUG(best_candidate);

		return best_candidate[0].device;
	}

	[[nodiscard]] ORION_FORCE_INLINE static constexpr Bool8 VkHasAllFlags(VkFlags flags,
	                                                                      VkFlags requested_flags) noexcept
	{
		return (flags & requested_flags) == requested_flags;
	}

	[[nodiscard]] static VkQueueData SelectLogicalDeviceQueues(VkPhysicalDevice physical_device)
	{
		ORION_ASSERT(physical_device != VK_NULL_HANDLE,
		             "[Vulkan] Failed to select VkQueue(s), because VkPhysicalDevice was invalid (VK_NULL_HANDLE).");

		UInt32 queue_family_property_count{};
		vkGetPhysicalDeviceQueueFamilyProperties2(physical_device, &queue_family_property_count, nullptr);

		Vector<VkQueueFamilyProperties2> queue_family_properties;
		queue_family_properties.AddZeroed(queue_family_property_count);

		// NOTE: Vulkan's validation layers spew a curious error, that the sType must be
		// VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2 when calling vkGetPhysicalDeviceQueueFamilyProperties2(...).
		for (USize index = 0; index < queue_family_property_count; ++index) {
			queue_family_properties[index].sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2;
		}

		vkGetPhysicalDeviceQueueFamilyProperties2(
			physical_device, &queue_family_property_count, queue_family_properties.Data());

		VkQueueData queue_data{};
		UInt32 queue_family_properties_size = static_cast<UInt32>(queue_family_properties.Size());
		UInt32 queue_priorities_needed      = 0;
		for (UInt32 family_index = 0; family_index < queue_family_properties_size; ++family_index) {
			const VkFlags queue_flags = queue_family_properties[family_index].queueFamilyProperties.queueFlags;
			UInt32 queue_count        = queue_family_properties[family_index].queueFamilyProperties.queueCount;
			Bool8 is_valid_queue      = false;

			// Prefer Queue Families which support all the requested queue types.
			if (VkHasAllFlags(queue_flags, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT)) {
				queue_data.queue_graphics_index = family_index;
				queue_data.queue_compute_index  = family_index;
				queue_data.queue_transfer_index = family_index;

				queue_data.queue_create_infos.AddConstruct(VkDeviceQueueCreateInfo{
					.sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
					.pNext            = nullptr,
					.flags            = 0,
					.queueFamilyIndex = family_index,
					.queueCount       = queue_count,
					.pQueuePriorities = nullptr,
				});
				queue_priorities_needed = queue_count;
				break;
			}

			if (VkHasAllFlags(queue_flags, VK_QUEUE_GRAPHICS_BIT)
			    && queue_data.queue_graphics_index == k_invalid_queue_index) {
				queue_data.queue_graphics_index = family_index;
				is_valid_queue                  = true;
			}
			if (VkHasAllFlags(queue_flags, VK_QUEUE_COMPUTE_BIT)
			    && queue_data.queue_compute_index == k_invalid_queue_index) {
				queue_data.queue_compute_index = family_index;
				is_valid_queue                 = true;
			}
			if (VkHasAllFlags(queue_flags, VK_QUEUE_TRANSFER_BIT)
			    && queue_data.queue_transfer_index == k_invalid_queue_index) {
				queue_data.queue_transfer_index = family_index;
				is_valid_queue                  = true;
			}

			// NOTE: Skip queue families, which do not support the requested queue types.
			if (!is_valid_queue) {
				continue;
			}

			queue_data.queue_create_infos.AddConstruct(VkDeviceQueueCreateInfo{
				.sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
				.pNext            = nullptr,
				.flags            = 0,
				.queueFamilyIndex = family_index,
				.queueCount       = queue_count,
				.pQueuePriorities = nullptr,
			});
			queue_priorities_needed += queue_count;
		}

		// Calculate queue priorities.
		queue_data.queue_priorities.AddZeroed(queue_priorities_needed);
		Float32* current_queue_priority = queue_data.queue_priorities.Data();
		for (USize index = 0; index < queue_data.queue_create_infos.Size(); ++index) {
			VkDeviceQueueCreateInfo& queue_create_info = queue_data.queue_create_infos[index];
			queue_create_info.pQueuePriorities         = current_queue_priority;

			UInt32 queue_count
			    = queue_family_properties[queue_create_info.queueFamilyIndex].queueFamilyProperties.queueCount;
			for (USize queue_index = 0; queue_index < queue_count; ++queue_index) {
				*current_queue_priority++ = 1.0f;
			}
		}

		return queue_data;
	}

	[[nodiscard]] static constexpr VkDevice CreateLogicalDevice(
		VkPhysicalDevice physical_device,
		ReadonlySpan<VkDeviceQueueCreateInfo> queue_create_infos) noexcept
	{
		ORION_ASSERT(physical_device != VK_NULL_HANDLE,
		             "[Vulkan] Failed to create VkDevice, because VkPhysicalDevice was invalid (VK_NULL_HANDLE).");
		ORION_ASSERT(queue_create_infos.Size() > 0,
		             "[Vulkan] Failed to create VkDevice, because no VkDeviceQueueCreateInfo(s) were passed (size=0).");

		static constexpr Array k_device_extensions_names = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

		VkPhysicalDeviceVulkan13Features enabled_13_features{};
		enabled_13_features.sType            = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
		enabled_13_features.pNext            = nullptr;
		enabled_13_features.synchronization2 = VK_TRUE;
		enabled_13_features.dynamicRendering = VK_TRUE;

		VkPhysicalDeviceVulkan12Features enabled_12_features{};
		enabled_12_features.sType              = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
		enabled_12_features.pNext              = &enabled_13_features;
		enabled_12_features.descriptorIndexing = VK_TRUE;
		enabled_12_features.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
		enabled_12_features.descriptorBindingVariableDescriptorCount  = VK_TRUE;
		enabled_12_features.descriptorBindingVariableDescriptorCount  = VK_TRUE;
		enabled_12_features.runtimeDescriptorArray                    = VK_TRUE;
		enabled_12_features.bufferDeviceAddress                       = VK_TRUE;

		VkPhysicalDeviceFeatures enabled_10_features{};
		enabled_10_features.samplerAnisotropy = VK_TRUE;

		VkDeviceCreateInfo logical_device_create_info{
			.sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
			.pNext                   = &enabled_12_features,
			.flags                   = 0,
			.queueCreateInfoCount    = static_cast<UInt32>(queue_create_infos.Size()),
			.pQueueCreateInfos       = queue_create_infos.Data(),
			.enabledLayerCount       = 0 /* Deprecated */,
			.ppEnabledLayerNames     = nullptr /* Deprecated */,
			.enabledExtensionCount   = k_device_extensions_names.Size(),
			.ppEnabledExtensionNames = k_device_extensions_names.Data(),
			.pEnabledFeatures        = &enabled_10_features,
		};
		VkDevice logical_device = VK_NULL_HANDLE;
		VkResult result = vkCreateDevice(physical_device, &logical_device_create_info, nullptr, &logical_device);
		if (result != VK_SUCCESS) {
			ORION_LOG_ERROR("[Vulkan] Failed to create VkDevice, because call to vkCreateDevice has failed ({}).",
			                VulkanResultName(result));
			return VK_NULL_HANDLE;
		}

		volkLoadDevice(logical_device);

		return logical_device;
	}

	[[nodiscard]] static constexpr VmaAllocator CreateVmaAllocator(VkInstance instance,
	                                                               VkPhysicalDevice physical_device,
	                                                               VkDevice logical_device) noexcept
	{
		ORION_ASSERT(instance != VK_NULL_HANDLE,
		             "[Vulkan] Failed to create VmaAllocator, because VkInstance was invalid (VK_NULL_HANDLE).");
		ORION_ASSERT(physical_device != VK_NULL_HANDLE,
		             "[Vulkan] Failed to create VmaAllocator, because VkPhysicalDevice was invalid (VK_NULL_HANDLE).");
		ORION_ASSERT(logical_device != VK_NULL_HANDLE,
		             "[Vulkan] Failed to create VmaAllocator, because VkDevice was invalid (VK_NULL_HANDLE).");

		VmaVulkanFunctions vma_vulkan_functions{};
		VmaAllocatorCreateInfo vma_allocator_create_info{
			.flags                          = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
			.physicalDevice                 = physical_device,
			.device                         = logical_device,
			.preferredLargeHeapBlockSize    = 0 /* use default */,
			.pAllocationCallbacks           = nullptr,
			.pDeviceMemoryCallbacks         = nullptr,
			.pHeapSizeLimit                 = nullptr,
			.pVulkanFunctions               = &vma_vulkan_functions,
			.instance                       = instance,
			.vulkanApiVersion               = k_vulkan_api_version,
			.pTypeExternalMemoryHandleTypes = nullptr,
		};
		vmaImportVulkanFunctionsFromVolk(&vma_allocator_create_info, &vma_vulkan_functions);

		VmaAllocator vma_allocator = VK_NULL_HANDLE;
		if (VkResult result = vmaCreateAllocator(&vma_allocator_create_info, &vma_allocator); result != VK_SUCCESS) {
			ORION_LOG_ERROR(
				"[Vulkan] Failed to create VmaAllocator, because call to vmaCreateAllocator has failed ({}).",
				VulkanResultName(result));
			return VK_NULL_HANDLE;
		}
		return vma_allocator;
	}

	[[nodiscard]] static constexpr VkQueue GetLogicalQueue(VkDevice logical_device, UInt32 queue_index) noexcept
	{
		ORION_ASSERT(logical_device != VK_NULL_HANDLE,
		             "[Vulkan] Failed to acquire VkQueue, because VkDevice was invalid (VK_NULL_HANDLE).");

		VkQueue queue = VK_NULL_HANDLE;
		vkGetDeviceQueue(logical_device, queue_index, 0, &queue);
		return queue;
	}

	[[nodiscard]] static constexpr VkSurfaceKHR CreateSurface(VkInstance instance, GLFWwindow* window_handle) noexcept
	{
		ORION_ASSERT(instance != VK_NULL_HANDLE,
		             "[Vulkan] Failed to create VkSurfaceKHR, because VkDevice was invalid (VK_NULL_HANDLE).");
		ORION_ASSERT(window_handle != VK_NULL_HANDLE,
		             "[Vulkan] Failed to create VkSurfaceKHR, because GLFWwindow was invalid (nullptr).");

		VkSurfaceKHR surface = VK_NULL_HANDLE;
		if (VkResult result = glfwCreateWindowSurface(instance, window_handle, nullptr, &surface);
		    result != VK_SUCCESS) {
			ORION_LOG_ERROR(
				"[Vulkan] Failed to create VkSurfaceKHR, because call to glfwCreateWindowSurface has failed ({}).",
				VulkanResultName(result));
			return VK_NULL_HANDLE;
		}
		return surface;
	}

	[[nodiscard]] static constexpr Optional<SwapchainVk> CreateSwapchain(VkDevice logical_device,
	                                                                     VkPhysicalDevice physical_device,
	                                                                     VkSurfaceKHR surface) noexcept
	{
		ORION_ASSERT(physical_device != VK_NULL_HANDLE,
		             "[Vulkan] Failed to acquire VkSurfaceCapabilitiesKHR, because VkPhysicalDevice was invalid "
		             "(VK_NULL_HANDLE).");
		ORION_ASSERT(
			surface != VK_NULL_HANDLE,
			"[Vulkan] Failed to acquire VkSurfaceCapabilitiesKHR, because VkSurfaceKHR was invalid (VK_NULL_HANDLE).");

		// -------------------------------------------------------------------------------- //
		// Query surface capabilities.
		// -------------------------------------------------------------------------------- //
		VkSurfaceCapabilitiesKHR surface_capabilities;
		{
			VkResult surface_capabilities_result
			    = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device, surface, &surface_capabilities);
			if (surface_capabilities_result != VK_SUCCESS) {
				ORION_LOG_ERROR(
					"[Vulkan] Failed to acquire VkSurfaceCapabilitiesKHR, because call to "
					"vkGetPhysicalDeviceSurfaceCapabilitiesKHR has failed ({}).",
					VulkanResultName(surface_capabilities_result));
				return k_null_option;
			}
		}

		// -------------------------------------------------------------------------------- //
		// Query supported surface formats.
		// -------------------------------------------------------------------------------- //
		// NOTE: VK_FORMAT_R8G8B8_UNORM format and VK_COLOR_SPACE_SRGB_NONLINEAR_KHR color space are guaranteed to be
		// available by the Vulkan spec.
		VkSurfaceFormatKHR surface_format = {
			.format     = VK_FORMAT_R8G8B8_UNORM,
			.colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
		};
		{
			UInt32 surface_formats_count = 0UL;
			VkResult surface_formats_result
			    = vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device, surface, &surface_formats_count, nullptr);
			if (!IsVulkanQueryCallSuccessful<VulkanQueryCheckType::CheckWithoutCount>(surface_formats_result,
			                                                                          surface_formats_count)) {
				ORION_LOG_ERROR(
					"[Vulkan] Failed to acquire the count of VkSurfaceFormatKHR(s) supported by the VkPhysicalDevice, "
					"because call to vkGetPhysicalDeviceSurfaceFormatsKHR has failed (result={}, count={}).",
					VulkanResultName(surface_formats_result),
					surface_formats_count);
				return k_null_option;
			}

			Vector<VkSurfaceFormatKHR> surface_formats{};
			surface_formats.AddZeroed(surface_formats_count);
			surface_formats_result = vkGetPhysicalDeviceSurfaceFormatsKHR(
				physical_device, surface, &surface_formats_count, surface_formats.Data());
			if (!IsVulkanQueryCallSuccessful<VulkanQueryCheckType::CheckWithoutCount>(surface_formats_result,
			                                                                          surface_formats_count)) {
				ORION_LOG_ERROR(
					"[Vulkan] Failed to acquire VkSurfaceFormatKHR(s) supported by the VkPhysicalDevice, because call "
					"to vkGetPhysicalDeviceSurfaceFormatsKHR has failed (result={}, count={}).",
					VulkanResultName(surface_formats_result),
					surface_formats_count);
				return k_null_option;
			}

			for (USize index = 0UL; index < surface_formats.Size(); ++index) {
				VkSurfaceFormatKHR candidate_surface_format = surface_formats[index];

				// TODO(SandNoodle): Find a better way of choosing preferred surface formats.
				if (candidate_surface_format.format == VK_FORMAT_R8G8B8_UNORM
				    && candidate_surface_format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
					surface_format = candidate_surface_format;
					break;
				}
			}

			// NOTE: In case of not getting the preferred VkSurfaceFormatKHR - take the first one.
			if (surface_formats_count > 0) [[likely]] {
				surface_format = surface_formats[0];
			}
		}

		// -------------------------------------------------------------------------------- //
		// Query supported present modes.
		// -------------------------------------------------------------------------------- //
		// NOTE: VK_PRESENT_MODE_FIFO_KHR is the only mode that is guaranteed to be available by the Vulkan spec.
		VkPresentModeKHR present_mode = VK_PRESENT_MODE_FIFO_KHR;
		{
			UInt32 present_modes_count = 0UL;
			VkResult present_mode_result
			    = vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device, surface, &present_modes_count, nullptr);
			if (!IsVulkanQueryCallSuccessful(present_mode_result, present_modes_count)) {
				ORION_LOG_ERROR(
					"[Vulkan] Failed to acquire the amount of VkPresentModeKHR(s) supported by the VkPhysicalDevice, "
					"because call to vkGetPhysicalDeviceSurfacePresentModesKHR has failed (result={}, count={}).",
					VulkanResultName(present_mode_result),
					present_modes_count);
				return k_null_option;
			}

			Vector<VkPresentModeKHR> present_modes{};
			present_modes.AddZeroed(present_modes_count);
			present_mode_result = vkGetPhysicalDeviceSurfacePresentModesKHR(
				physical_device, surface, &present_modes_count, present_modes.Data());
			if (!IsVulkanQueryCallSuccessful(present_mode_result, present_modes_count)) {
				ORION_LOG_ERROR(
					"[Vulkan] Failed to acquire VkPresentModeKHR(s) supported by the VkPhysicalDevice, "
					"because call to vkGetPhysicalDeviceSurfacePresentModesKHR has failed (result={}, count={}).",
					VulkanResultName(present_mode_result),
					present_modes_count);
				return k_null_option;
			}

			// TODO(SandNoodle): Make this configurable.
			// Select the preferred present mode based on the VSyncMode.
			VSyncMode vsync_mode                                   = VSyncMode::Off;
			ReadonlySpan<VkPresentModeKHR> preferred_present_modes = GetPreferredPresentModes(vsync_mode);
			Bool8 has_found_preferred_present_mode                 = false;
			for (VkPresentModeKHR preferred_present_mode : preferred_present_modes) {
				for (VkPresentModeKHR candidate_present_mode : present_modes) {
					if (preferred_present_mode == candidate_present_mode) {
						present_mode                     = candidate_present_mode;
						has_found_preferred_present_mode = true;
						break;
					}
				}

				if (has_found_preferred_present_mode) {
					break;
				}
			}
		}

		// -------------------------------------------------------------------------------- //
		// Determine swapchain image's VkExtent2D.
		// -------------------------------------------------------------------------------- //
		VkExtent2D image_extent = surface_capabilities.currentExtent;
		{
			Bool8 is_manual_extent = image_extent.width == 0xFFFFFFFF || image_extent.height == 0xFFFFFFFF;
			if (is_manual_extent) {
				// TODO(SandNoodle): Make this configurable based on window's size.
				image_extent = VkExtent2D{ .width = 1920, .height = 1080 };
			}
			VkExtent2D extent_min = surface_capabilities.minImageExtent;
			VkExtent2D extent_max = surface_capabilities.maxImageExtent;
			image_extent.width    = Math::Clamp<UInt32>(image_extent.width, extent_min.width, extent_max.width);
			image_extent.height   = Math::Clamp<UInt32>(image_extent.height, extent_min.height, extent_max.height);
		}

		// -------------------------------------------------------------------------------- //
		// Determine swapchain image count.
		// -------------------------------------------------------------------------------- //
		UInt32 image_count = 0UL;
		{
			UInt32 image_count_min = surface_capabilities.minImageCount;
			UInt32 image_count_max = surface_capabilities.maxImageCount;
			image_count            = Math::Clamp<UInt32>(2, image_count_min, image_count_max);
		}

		// -------------------------------------------------------------------------------- //
		// Create the swapchain.
		// -------------------------------------------------------------------------------- //
		VkSwapchainCreateInfoKHR swapchain_create_info{
			.sType                 = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
			.pNext                 = nullptr,
			.flags                 = 0,
			.surface               = surface,
			.minImageCount         = image_count,
			.imageFormat           = surface_format.format,
			.imageColorSpace       = surface_format.colorSpace,
			.imageExtent           = image_extent,
			.imageArrayLayers      = 1,
			.imageUsage            = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
			.imageSharingMode      = VK_SHARING_MODE_EXCLUSIVE,  // NOTE: We assume graphics queue can also present!
			.queueFamilyIndexCount = 0,
			.pQueueFamilyIndices   = nullptr,
			.preTransform          = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
			.compositeAlpha        = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
			.presentMode           = present_mode,
			.clipped               = VK_FALSE,
			.oldSwapchain          = VK_NULL_HANDLE,
		};
		VkSwapchainKHR swapchain = VK_NULL_HANDLE;
		VkResult result          = vkCreateSwapchainKHR(logical_device, &swapchain_create_info, nullptr, &swapchain);
		if (result != VK_SUCCESS) [[unlikely]] {
			ORION_LOG_ERROR(
				"[Vulkan] Failed to create VkSwapchainKHR, because call to vkCreateSwapchainKHR has failed ({}).",
				VulkanResultName(result));
			return k_null_option;
		}

		// -------------------------------------------------------------------------------- //
		// Acquire allocated VkImage(s) from VkSwapchainKHR & create VkImageViews to them.
		// -------------------------------------------------------------------------------- //
		Vector<VkImage> swapchain_images{};
		Vector<VkImageView> swapchain_image_views{};
		{
			UInt32 swapchain_image_count = 0UL;
			VkResult swapchain_image_result
			    = vkGetSwapchainImagesKHR(logical_device, swapchain, &swapchain_image_count, nullptr);
			if (!IsVulkanQueryCallSuccessful(swapchain_image_result, swapchain_image_count)) {
				ORION_LOG_ERROR(
					"[Vulkan] Failed to acquire the amount of VkImage(s) from the VkSwapchainKHR, "
					"because call to vkGetSwapchainImagesKHR has failed (result={}, count={}).",
					VulkanResultName(swapchain_image_result),
					swapchain_image_count);
				return k_null_option;
			}

			swapchain_images.AddZeroed(swapchain_image_count);
			swapchain_image_result
			    = vkGetSwapchainImagesKHR(logical_device, swapchain, &swapchain_image_count, swapchain_images.Data());
			if (!IsVulkanQueryCallSuccessful(swapchain_image_result, swapchain_image_count)) {
				ORION_LOG_ERROR(
					"[Vulkan] Failed to acquire VkImage(s) from the VkSwapchainKHR, "
					"because call to vkGetSwapchainImagesKHR has failed (result={}, count={}).",
					VulkanResultName(swapchain_image_result),
					swapchain_image_count);
				return k_null_option;
			}

			swapchain_image_views.AddZeroed(swapchain_image_count);
			for (USize index = 0UL; index < swapchain_image_count; ++index) {
				VkComponentMapping component_mapping{};  // NOTE: No RGBA remapping.
				VkImageSubresourceRange image_subresource_range{
					.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
					.baseMipLevel   = 0,
					.levelCount     = 1,
					.baseArrayLayer = 0,
					.layerCount     = 1,
				};
				VkImageViewCreateInfo create_info{
					.sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
					.pNext            = nullptr,
					.flags            = 0,
					.image            = swapchain_images[index],
					.viewType         = VK_IMAGE_VIEW_TYPE_2D,
					.format           = surface_format.format,
					.components       = component_mapping,
					.subresourceRange = image_subresource_range,
				};

				VkResult swapchain_image_view_result
				    = vkCreateImageView(logical_device, &create_info, nullptr, &swapchain_image_views[index]);
				if (swapchain_image_view_result != VK_SUCCESS) [[unlikely]] {
					ORION_LOG_ERROR(
						"[Vulkan] Failed to create VkImageView(s) from the VkSwapchainKHR's VkImage, "
						"because call to vkCreateImageView has failed (result={}, index={}).",
						VulkanResultName(swapchain_image_result),
						index);
					return k_null_option;
				}
			}
		}

		return (SwapchainVk){
			.swapchain             = swapchain,
			.swapchain_images      = swapchain_images,
			.swapchain_image_views = swapchain_image_views,
		};
	}

	static constexpr void DestroySwapchain(SwapchainVk& swapchain, VkDevice logical_device) noexcept
	{
		ORION_ASSERT(logical_device != VK_NULL_HANDLE,
		             "[Vulkan] Failed to destroy VkSwapchainKHR, because VkDevice was invalid (VK_NULL_HANDLE).");

		for (VkImageView swapchain_image_view : swapchain.swapchain_image_views) {
			vkDestroyImageView(logical_device, swapchain_image_view, nullptr);
		}

		// NOTE: Also destroys VkSwapchainKHR associated VkImage(s).
		vkDestroySwapchainKHR(logical_device, swapchain.swapchain, nullptr);

		swapchain.swapchain = VK_NULL_HANDLE;
		swapchain.swapchain_images.Clear();
		swapchain.swapchain_image_views.Clear();
	}

	// TODO(SandNoodle): Move this out of the RenderDevice.
	// TODO(SandNoodle): Drop the GLFW dependency?
	[[nodiscard]] static constexpr GLFWwindow* CreateWindow() noexcept
	{
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

		glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);
		glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
		glfwWindowHint(GLFW_CENTER_CURSOR, GLFW_TRUE);
		glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

		// TODO(SandNoodle): Make these configurable.
		GLFWwindow* window = glfwCreateWindow(1280, 720, ORION_ENGINE_NAME, nullptr, nullptr);
		if (!window) [[unlikely]] {
			ORION_LOG_ERROR("[Vulkan] Failed to create GLFWWindow, because call to glfwCreateWindow has failed.");
			return nullptr;
		}
		return window;
	}

#define ORION_VULKAN_CHECK_INITIALIZED(Handle)     \
	if ((Handle) == VK_NULL_HANDLE) [[unlikely]] { \
		return false;                              \
	}

#define ORION_VULKAN_CHECK_INITIALIZED_OPTIONAL(Handle) \
	if ((Handle).IsNull()) [[unlikely]] {               \
		return false;                                   \
	}

	Bool8 RenderDeviceVk::Initialize() noexcept
	{
		// -------------------------------------------------------------------------------- //
		// Stage: Create Vulkan instance (VkInstance).
		// -------------------------------------------------------------------------------- //
		VkInstance instance = CreateVulkanInstance();
		ORION_VULKAN_CHECK_INITIALIZED(instance);

		// -------------------------------------------------------------------------------- //
		// Stage: Select physical device (VkPhysicalDevice).
		// -------------------------------------------------------------------------------- //
		VkPhysicalDevice physical_device = SelectPhysicalDevice(instance);
		ORION_VULKAN_CHECK_INITIALIZED(physical_device);

		// -------------------------------------------------------------------------------- //
		// Stage: Create logical device (VkDevice) & query its queues (VkQueue(s)).
		// -------------------------------------------------------------------------------- //
		VkQueueData queue_data  = SelectLogicalDeviceQueues(physical_device);
		VkDevice logical_device = CreateLogicalDevice(physical_device, ReadonlySpan(queue_data.queue_create_infos));
		ORION_VULKAN_CHECK_INITIALIZED(logical_device);
		VkQueue queue_graphics = GetLogicalQueue(logical_device, queue_data.queue_graphics_index);
		VkQueue queue_compute  = GetLogicalQueue(logical_device, queue_data.queue_compute_index);
		VkQueue queue_transfer = GetLogicalQueue(logical_device, queue_data.queue_transfer_index);

		// -------------------------------------------------------------------------------- //
		// Stage: Create Vulkan Memory Allocator (VMA)
		// -------------------------------------------------------------------------------- //
		VmaAllocator vma_allocator = CreateVmaAllocator(instance, physical_device, logical_device);
		ORION_VULKAN_CHECK_INITIALIZED(vma_allocator);

		GLFWwindow* window_handle = CreateWindow();
		ORION_VULKAN_CHECK_INITIALIZED(window_handle);

		// -------------------------------------------------------------------------------- //
		// Stage: Create surface (VkSurfaceKHR)
		// -------------------------------------------------------------------------------- //
		VkSurfaceKHR surface = CreateSurface(instance, window_handle);
		ORION_VULKAN_CHECK_INITIALIZED(surface);

		// -------------------------------------------------------------------------------- //
		// Stage: Create Swapchain (VkSwapchain).
		// -------------------------------------------------------------------------------- //
		Optional<SwapchainVk> swapchain_result = CreateSwapchain(logical_device, physical_device, surface);
		ORION_VULKAN_CHECK_INITIALIZED_OPTIONAL(swapchain_result);

		// -------------------------------------------------------------------------------- //
		// Stage: Initialize members.
		// -------------------------------------------------------------------------------- //
		_instance        = instance;
		_physical_device = physical_device;
		_logical_device  = logical_device;
		_vma_allocator   = vma_allocator;

		_queue_graphics       = queue_graphics;
		_queue_compute        = queue_compute;
		_queue_transfer       = queue_transfer;
		_queue_graphics_index = queue_data.queue_graphics_index;
		_queue_compute_index  = queue_data.queue_compute_index;
		_queue_transfer_index = queue_data.queue_transfer_index;

		_surface   = surface;
		_swapchain = Move(swapchain_result.Value());

		return true;
	}
#undef ORION_VULKAN_CHECK_INITIALIZED
#undef ORION_VULKAN_CHECK_INITIALIZED_OPTIONAL

	Bool8 RenderDeviceVk::Shutdown() noexcept
	{
		vkDeviceWaitIdle(_logical_device);

		DestroySwapchain(_swapchain, _logical_device);
		vkDestroySurfaceKHR(_instance, _surface, nullptr);

		vmaDestroyAllocator(_vma_allocator);
		vkDestroyDevice(_logical_device, nullptr);
		vkDestroyInstance(_instance, nullptr);
		return true;
	}

	[[nodiscard]] static constexpr StringView VulkanResultName(VkResult result) noexcept
	{
#define ORION_VULKAN_RESULT_CASE(Case) \
	case Case:                         \
		return StringView(#Case);

		switch (result) {
			ORION_VULKAN_RESULT_CASE(VK_SUCCESS);
			ORION_VULKAN_RESULT_CASE(VK_NOT_READY);
			ORION_VULKAN_RESULT_CASE(VK_TIMEOUT);
			ORION_VULKAN_RESULT_CASE(VK_EVENT_SET);
			ORION_VULKAN_RESULT_CASE(VK_EVENT_RESET);
			ORION_VULKAN_RESULT_CASE(VK_INCOMPLETE);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_OUT_OF_HOST_MEMORY);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_OUT_OF_DEVICE_MEMORY);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_INITIALIZATION_FAILED);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_DEVICE_LOST);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_MEMORY_MAP_FAILED);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_LAYER_NOT_PRESENT);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_EXTENSION_NOT_PRESENT);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_FEATURE_NOT_PRESENT);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_INCOMPATIBLE_DRIVER);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_TOO_MANY_OBJECTS);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_FORMAT_NOT_SUPPORTED);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_FRAGMENTED_POOL);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_UNKNOWN);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_OUT_OF_POOL_MEMORY);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_INVALID_EXTERNAL_HANDLE);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_FRAGMENTATION);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS);
			ORION_VULKAN_RESULT_CASE(VK_PIPELINE_COMPILE_REQUIRED);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_NOT_PERMITTED);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_SURFACE_LOST_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_NATIVE_WINDOW_IN_USE_KHR);
			ORION_VULKAN_RESULT_CASE(VK_SUBOPTIMAL_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_OUT_OF_DATE_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_INCOMPATIBLE_DISPLAY_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_VALIDATION_FAILED_EXT);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_INVALID_SHADER_NV);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_IMAGE_USAGE_NOT_SUPPORTED_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_VIDEO_PICTURE_LAYOUT_NOT_SUPPORTED_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_VIDEO_PROFILE_OPERATION_NOT_SUPPORTED_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_VIDEO_PROFILE_FORMAT_NOT_SUPPORTED_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_VIDEO_PROFILE_CODEC_NOT_SUPPORTED_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_VIDEO_STD_VERSION_NOT_SUPPORTED_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT);
			ORION_VULKAN_RESULT_CASE(VK_THREAD_IDLE_KHR);
			ORION_VULKAN_RESULT_CASE(VK_THREAD_DONE_KHR);
			ORION_VULKAN_RESULT_CASE(VK_OPERATION_DEFERRED_KHR);
			ORION_VULKAN_RESULT_CASE(VK_OPERATION_NOT_DEFERRED_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_INVALID_VIDEO_STD_PARAMETERS_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_COMPRESSION_EXHAUSTED_EXT);
			ORION_VULKAN_RESULT_CASE(VK_INCOMPATIBLE_SHADER_BINARY_EXT);
			ORION_VULKAN_RESULT_CASE(VK_PIPELINE_BINARY_MISSING_KHR);
			ORION_VULKAN_RESULT_CASE(VK_ERROR_NOT_ENOUGH_SPACE_KHR);
			ORION_VULKAN_RESULT_CASE(VK_RESULT_MAX_ENUM);
			default:
				return StringView("<Unknown>");
		}
#undef ORION_VULKAN_RESULT_CASE
	}
}  // namespace Orion::Engine::Platform::Graphics::Vulkan

#endif  // ORION_GRAPHICS_VULKAN
