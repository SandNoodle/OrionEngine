#pragma once

#include "OrionEngine.h"

#include "Core/Standard/Containers/Function.h"
#include "Core/Standard/Containers/String.h"
#include "Core/Standard/Containers/StringView.h"
#include "Core/Standard/Containers/Vector.h"
#include "Core/Standard/EnumFlag.h"
#include "Core/Standard/Handle.h"

namespace Orion::Engine::Platform
{
	/// @brief Structure holding capabilities of the underlying platform.
	struct PlatformInfo
	{
		StringView system_name;
		UInt64 page_size_in_bytes;
		UInt64 large_page_size_in_bytes;
		UInt64 clock_frequency;
		UInt32 logical_processor_count;
	};

	/// @brief Enumeration describing access type of the platform's file.
	enum class PlatformFileAccessFlags : UInt8
	{
		None  = 0x0,
		Read  = 0x1,
		Write = 0x2,

		All = Read | Write,
	};
	ORION_ENUM_FLAG(PlatformFileAccessFlags);

	/// @brief Enumeration describing what kind of behavior should be used when listing files from a given path.
	enum class PlatformListOption : Bool8
	{
		NonRecursive = false,
		Recursive    = true,
	};

	/// @brief Structure holding metadata of the platform's file.
	struct PlatformFileStat
	{
		String file_name;
		UInt64 size_in_bytes;
		UInt64 unix_time_created;
		UInt64 unix_time_last_modified;
		UInt64 unix_time_last_accessed;
		PlatformFileAccessFlags access_flags;
	};

	/// @brief Represents a handle to a single thread of execution.
	/// @see https://en.wikipedia.org/wiki/Thread_(computing)
	ORION_DEFINE_OPAQUE_HANDLE(PlatformThread);

	/// @brief Pointer to a function to be executed by the PlatformThread.
	using PlatformThreadFn = Function<void(void*)>;

	/// @brief Represents a handle to platform's mutex primitive.
	ORION_DEFINE_OPAQUE_HANDLE(PlatformMutex)

	/// @brief Represents a handle to platform's condition variable primitive.
	ORION_DEFINE_OPAQUE_HANDLE(PlatformConditionVariable)

	/// @brief Structure describing creation options of Platform's native window.
	struct PlatformWindowConfig
	{
		String title{ ORION_ENGINE_NAME };
		UInt16 width{ 1280 };
		UInt16 height{ 720 };
		Int32 position_x{ 0 };
		Int32 position_y{ 0 };
		Bool8 is_visible{ true };
		Bool8 is_resizable{ true };
		Bool8 is_fullscreen{ false };
	};

	/// @brief Represents a handle to Platform's native window.
	ORION_DEFINE_OPAQUE_HANDLE(PlatformWindow);

	/// @brief Represents a native handle to a Platform's window.
	/// @warning It is assumed, that the caller knows its underlying type.
	ORION_DEFINE_UNTYPED_HANDLE(PlatformWindowNativeHandle);

	/// @brief Initializes the underlying Platform and prepares it for further use.
	/// @warning Calling Engine::Platform methods without initializing it first is potentially crashing undefined
	/// behavior.
	/// @warning Must be called exactly once!
	[[nodiscard]] Bool8 Initialize() noexcept;

	/// @brief Shutdowns the Platform (System).
	/// @warning Calling Engine::Platform methods after shutting down is potentially crashing undefined behavior.
	/// @warning Must be called exactly once!
	[[nodiscard]] Bool8 Shutdown() noexcept;

	/// @brief Queries and returns capabilities of the underlying platform.
	[[nodiscard]] PlatformInfo GetPlatformInfo() noexcept;

	/// @brief Queries the underlying platform for the current clock time (since the application start).
	/// @warning Resolution is Platform dependent (see: PlatformInfo).
	[[nodiscard]] UInt64 TimeCurrent() noexcept;

	/// @brief Queries the underlying platform and creates new file under a given \p path.
	/// @param[IN, REQUIRED] path Path to the file.
	/// @param[IN, REQUIRED] flags Access flags to the new file, i.e. should the file be readable, writable, etc.
	/// @warning Will not override existing files.
	/// @warning DO NOT USE DIRECTLY! All filesystem calls should be handled through the Platform::FileSystem
	/// module.
	[[nodiscard]] Bool8 FileCreate(StringView path, PlatformFileAccessFlags flags) noexcept;

	/// @brief Queries the underlying platform and removes file under a given \p path.
	/// @param[IN, REQUIRED] path Path to the file.
	/// @warning DO NOT USE DIRECTLY! All filesystem calls should be handled through the Platform::FileSystem module.
	[[nodiscard]] Bool8 FileRemove(StringView path) noexcept;

	/// @brief Queries the underlying platform to check that file exists under a given path.
	/// @param[IN, REQUIRED] path Path to the file.
	/// @warning DO NOT USE DIRECTLY! All filesystem calls should be handled through the Platform::FileSystem module.
	[[nodiscard]] Bool8 FileExists(StringView path) noexcept;

	/// @brief Queries the underlying platform to acquire metadata about the file under a given path.
	/// @warning Assumes that FileExists(...) was called beforehand, i.e. file exists.
	/// @param[IN, REQUIRED] path Path to the file.
	/// @warning DO NOT USE DIRECTLY! All filesystem calls should be handled through the Platform::FileSystem module.
	[[nodiscard]] PlatformFileStat StatFile(StringView path) noexcept;

	/// @brief Queries the underlying platform and stats the list of file under a given \p path.
	/// @param[IN, REQUIRED] path Path to the directory.
	/// @param[IN, REQUIRED] list_option What kind of behavior should be used when iterating over \p path.
	/// @warning DO NOT USE DIRECTLY! All filesystem calls should be handled through the Platform::FileSystem module.
	[[nodiscard]] Vector<PlatformFileStat> ListFiles(StringView path, PlatformListOption list_option) noexcept;

	/// @brief Queries the underlying platform and creates a new directory under a given \p path.
	/// @param[IN, REQUIRED] path Path to the directory to be created.
	/// @warning Will not create directories recursively!
	/// @warning DO NOT USE DIRECTLY! All filesystem calls should be handled through the Platform::FileSystem module.
	[[nodiscard]] Bool8 DirectoryCreate(StringView path) noexcept;

	/// @brief Queries the underlying platform and removes directory under a given \p path.
	/// @param[IN, REQUIRED] path Path to the directory to be removed .
	/// @warning Will not remove directories recursively!
	/// @warning DO NOT USE DIRECTLY! All filesystem calls should be handled through the Platform::FileSystem module.
	[[nodiscard]] Bool8 DirectoryRemove(StringView path) noexcept;

	/// @brief Queries the underlying platform to check that directory exists under a given path.
	/// @param[IN, REQUIRED] path Path to the directory.
	/// @warning DO NOT USE DIRECTLY! All filesystem calls should be handled through the Platform::FileSystem module.
	[[nodiscard]] Bool8 DirectoryExists(StringView path) noexcept;

	/// @brief Queries the underling platform and creates new thread that runs \p thread_function.
	/// @param[IN, REQUIRED] thread_function Function to be called on the thread.
	/// @param[IN, OPTIONAL] user_data User data that will be passed as an argument to the \p thread_function.
	/// @warning DO NOT USE DIRECTLY! All threaded calls should be handled through the TaskSystem.
	[[nodiscard]] PlatformThreadHandle ThreadCreate(PlatformThreadFn thread_function, void* user_data) noexcept;

	/// @brief Queries the underlying platform and destroys a given \p thread.
	/// @param[IN, REQUIRED] thread Thread to destroy.
	/// @warning DO NOT USE DIRECTLY! All threaded calls should be handled through the TaskSystem.
	void ThreadDestroy(PlatformThreadHandle thread) noexcept;

	/// @brief Queries the underlying platform and joins a given \p thread.
	/// @param[IN, REQUIRED] thread Thread to join.
	/// @warning DO NOT USE DIRECTLY! All threaded calls should be handled through the TaskSystem.
	void ThreadJoin(PlatformThreadHandle thread) noexcept;

	/// @brief Queries the underlying platform and detaches a given \p thread.
	/// @param[IN, REQUIRED] thread Thread to detach.
	/// @warning DO NOT USE DIRECTLY! All threaded calls should be handled through the TaskSystem.
	void ThreadDetach(PlatformThreadHandle thread) noexcept;

	/// @brief Queries the underlying platform and suspends the calling thread for \p nanoseconds.
	/// @param[IN, REQUIRED] nanoseconds Duration of the thread suspension.
	/// @warning Suspension may NOT be exact on some platforms due to thread scheduling.
	void ThreadSleep(UInt64 nanoseconds) noexcept;

	/// @brief Queries the underlying platform and sets affinity of a given \p thread.
	/// @param[IN, REQUIRED] thread Thread of which to set the affinity.
	/// @param[IN, REQUIRED] affinity Affinity to set.
	/// @return Returns true if the operation succeeded, false otherwise.
	/// @warning DO NOT USE DIRECTLY! All threaded calls should be handled through the TaskSystem.
	[[nodiscard]] Bool8 ThreadSetAffinity(PlatformThreadHandle thread, USize affinity) noexcept;

	/// @brief Queries the underlying platform and creates a new mutex primitive.
	/// @warning DO NOT USE DIRECTLY! All mutex operations should be handled through the Mutex class.
	[[nodiscard]] PlatformMutexHandle MutexCreate() noexcept;

	/// @brief Queries the underlying platform and destroys given mutex primitive.
	/// @param[IN, REQUIRED] mutex Mutex to be destroyed.
	/// @warning DO NOT USE DIRECTLY! All mutex operations should be handled through the Mutex class.
	void MutexDestroy(PlatformMutexHandle mutex) noexcept;

	/// @brief Queries the underlying platform and locks a mutex primitive.
	/// Blocks the calling thread until the call succeeds.
	/// @param[IN, REQUIRED] mutex Mutex to be locked.
	/// @return Returns true if the operation succeeded, false otherwise.
	[[nodiscard]] Bool8 MutexLock(PlatformMutexHandle mutex) noexcept;

	/// @brief Queries the underlying platform and unlocks the mutex primitive.
	/// @param[IN, REQUIRED] mutex Mutex to be locked.
	/// @return Returns true if the operation succeeded, false otherwise.
	[[nodiscard]] Bool8 MutexUnlock(PlatformMutexHandle mutex) noexcept;

	/// @brief Queries the underlying platform and creates a new condition variable primitive.
	/// @warning DO NOT USE DIRECTLY! All ConditionVariable operations should be handled through the ConditionVariable
	/// class.
	[[nodiscard]] PlatformConditionVariableHandle ConditionVariableCreate() noexcept;

	/// @brief Queries the underlying platform and destroys given condition variable primitive.
	/// @param[IN, REQUIRED] condition_variable Condition Variable to be destroyed.
	/// @warning DO NOT USE DIRECTLY! All ConditionVariable operations should be handled through the ConditionVariable
	/// class.
	void ConditionVariableDestroy(PlatformConditionVariableHandle condition_variable) noexcept;

	/// @brief Queries the underlying platform and notifies one thread waiting on this \p condition_variable.
	/// @param[IN, REQUIRED] condition_variable Condition variable on which threads currently wait.
	/// @warning DO NOT USE DIRECTLY! All ConditionVariable operations should be handled through the ConditionVariable
	/// class.
	void ConditionVariableNotifyOne(PlatformConditionVariableHandle condition_variable);

	/// @brief Queries the underlying platform and notifies all threads waiting on this \p condition_variable.
	/// @param[IN, REQUIRED] condition_variable Condition variable on which threads currently wait.
	/// @warning DO NOT USE DIRECTLY! All ConditionVariable operations should be handled through the ConditionVariable
	/// class.
	void ConditionVariableNotifyAll(PlatformConditionVariableHandle condition_variable);

	/// @brief Queries the underlying platform and waits until \p condition_variable is signaled.
	/// @param[IN, REQUIRED] condition_variable Condition variable to wait on.
	/// @param[IN, REQUIRED] mutex Mutex to be locked by the condition variable.
	/// @return Returns true if the operation succeeded, false otherwise.
	/// @warning DO NOT USE DIRECTLY! All ConditionVariable operations should be handled through the ConditionVariable
	/// class.
	Bool8 ConditionVariableWait(PlatformConditionVariableHandle condition_variable, PlatformMutexHandle mutex) noexcept;

	/// @brief Queries the underlying platform and waits until \p condition_variable is signaled or timeout occurs.
	/// @param[IN, REQUIRED] condition_variable Condition variable to wait on.
	/// @param[IN, REQUIRED] mutex Mutex to be locked by the condition variable.
	/// @param[IN, REQUIRED] nanoseconds Duration of the wait.
	/// @return Returns true if the operation succeeded, false otherwise (i.e. timeout occurred).
	/// @warning DO NOT USE DIRECTLY! All ConditionVariable operations should be handled through the ConditionVariable
	/// class.
	Bool8 ConditionVariableWaitFor(PlatformConditionVariableHandle condition_variable,
	                               PlatformMutexHandle mutex,
	                               UInt64 nanoseconds) noexcept;

	/// @brief Queries the underlying platform and attempts to create a native window.
	/// @param[IN, REQUIRED] config Configuration options for the window.
	[[nodiscard]] PlatformWindowHandle WindowCreate(PlatformWindowConfig config) noexcept;

	/// @brief Queries the underlying platform and attempts to destroy provided native window.
	/// @param[IN, REQUIRED] window Window to destroy.
	void WindowDestroy(PlatformWindowHandle window) noexcept;

	/// @brief Queries the underlying platform and attempts to return a Platform's native handle to the \p window.
	/// @param[IN, REQUIRED] window Window of which the native handle will be returned.
	/// @returns Returns pointer to a valid handle if successful, nullptr otherwise.
	[[nodiscard]] PlatformWindowNativeHandle WindowNativeHandle(PlatformWindowHandle window) noexcept;

#if defined(ORION_GRAPHICS_VULKAN)
	namespace Internal::Vulkan
	{
		/// @brief Untyped handle to VkInstance (must be cast to VkInstance).
		ORION_DEFINE_UNTYPED_HANDLE(VulkanInstanceHandle)

		/// @brief Untyped handle to VkSurfaceKHR (must be cast to VkSurfaceKHR).
		ORION_DEFINE_UNTYPED_HANDLE(VulkanSurfaceHandle)

		/// @brief Queries the platform for the extensions needed to create a VkInstance.
		[[nodiscard]] Vector<CString> RequiredInstanceExtensionsForPlatform() noexcept;

		/// @brief Queries the platform and attempts to create a (drawing) surface for a given window.
		/// @param[IN, REQUIRED] instance_handle VkInstance to associate with the surface.
		/// @param[IN, REQUIRED] native_handle Native handle to Platform's window.
		/// @returns Returns valid handle to a surface if successful, nullptr otherwise.
		[[nodiscard]] VulkanSurfaceHandle CreateWindowSurface(VulkanInstanceHandle instance_handle,
		                                                      PlatformWindowNativeHandle native_handle) noexcept;
	}  // namespace Internal::Vulkan
#endif
}  // namespace Orion::Engine::Platform
