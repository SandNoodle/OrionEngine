#if defined(ORION_PLATFORM_WINDOWS)
#include "Platform/Platform.h"

#include "Core/Assert.h"
#include "Core/Standard/Memory/Allocators/ArenaAllocator.h"

#include <windef.h>

#include <fileapi.h>
#include <handleapi.h>
#include <memoryapi.h>
#include <processthreadsapi.h>
#include <synchapi.h>
#include <sysinfoapi.h>
#include <timeapi.h>
#include <winbase.h>

namespace Orion::Engine::Platform
{
	struct PlatformState
	{
		Bool8 is_initialized{ false };

		Memory::ArenaAllocator thread_allocator;
		Memory::ArenaAllocator mutex_allocator;
		Memory::ArenaAllocator condition_variable_allocator;

		LARGE_INTEGER clock_start_time;
		UINT timer_period_resolution;

		PlatformInfo platform_info;
	} platform_state;

	struct PlatformThread
	{
		PlatformThreadFn function;
		void* function_user_data;
		HANDLE handle;
		DWORD index;
	};

	struct PlatformMutex
	{
		SRWLOCK handle;
	};

	struct PlatformConditionVariable
	{
		CONDITION_VARIABLE handle;
	};

	[[nodiscard]] static constexpr CString SanitizePath(StringView path, StringView suffix = StringView()) noexcept
	{
		ORION_ASSERT_DEBUG(path.Size() > 0);
		ORION_ASSERT_DEBUG(path.Size() <= MAX_PATH);

		static String path_buffer{};
		path_buffer.Clear();
		path_buffer.Reserve(path.Size() + 1);
		path_buffer.AppendRange(path.begin(), path.end());
		if (!suffix.IsEmpty()) {
			path_buffer.AppendRange(suffix.begin(), suffix.end());
		}
		path_buffer.Append(static_cast<String::WideCharType>('\0'));  // Null terminator.
		return reinterpret_cast<CString>(path_buffer.Data());
	}

	[[nodiscard]] static constexpr StringView CombinePath(String& path_buffer,
	                                                      StringView base_path,
	                                                      StringView sub_path) noexcept
	{
		path_buffer.AppendRange(base_path.begin(), base_path.end());
		if (path_buffer.Back() != '/') {
			path_buffer.Append('/');
		}
		path_buffer.AppendRange(sub_path.begin(), sub_path.end());
		return StringView(path_buffer.begin(), path_buffer.end());
	}

	Bool8 Initialize() noexcept
	{
		if (platform_state.is_initialized) {
			return false;
		}

		// Query system capabilities.
		{
			SYSTEM_INFO system_info;
			GetSystemInfo(&system_info);

			LARGE_INTEGER performance_clock_frequency;
			QueryPerformanceFrequency(&performance_clock_frequency);

			PlatformInfo& platform_info            = platform_state.platform_info;
			platform_info.system_name              = StringView("Windows");
			platform_info.page_size_in_bytes       = static_cast<UInt64>(system_info.dwPageSize);
			platform_info.large_page_size_in_bytes = static_cast<UInt64>(GetLargePageMinimum());
			platform_info.clock_frequency          = static_cast<UInt64>(performance_clock_frequency.QuadPart);
			platform_info.logical_processor_count  = static_cast<UInt32>(system_info.dwNumberOfProcessors);
		}

		// Query the performance counter, so we can normalize TimeCurrent(...) relative to the engine's start.
		QueryPerformanceCounter(&platform_state.clock_start_time);

		// Query resolution range of the multimedia timers, so we can better control Sleep.
		{
			TIMECAPS tc;
			if (timeGetDevCaps(&tc, sizeof(TIMECAPS)) != TIMERR_NOERROR) {
				return false;
			}

			// NOTE: If possible try to force the 1ms timer resolution (lowest it can go for the API).
			platform_state.timer_period_resolution = Math::Clamp<UINT>(1, tc.wPeriodMin, tc.wPeriodMax);
		}

		platform_state.is_initialized = true;
		return true;
	}

	Bool8 Shutdown() noexcept
	{
		if (!platform_state.is_initialized) {
			return false;
		}
		platform_state.is_initialized = false;
		platform_state.thread_allocator.FreeAll();
		platform_state.mutex_allocator.FreeAll();
		platform_state.condition_variable_allocator.FreeAll();

		return true;
	}

	PlatformInfo GetPlatformInfo() noexcept
	{
		ORION_ASSERT_DEBUG(platform_state.is_initialized);
		return platform_state.platform_info;
	}

	UInt64 TimeCurrent() noexcept
	{
		LARGE_INTEGER current_time;
		QueryPerformanceCounter(&current_time);
		return static_cast<UInt64>(current_time.QuadPart - platform_state.clock_start_time.QuadPart);
	}

	[[nodiscard]] static constexpr DWORD ToNativeFlags(PlatformFileAccessFlags flags) noexcept
	{
		if (EnumHasAllFlags(flags, PlatformFileAccessFlags::All)) {
			return GENERIC_READ | GENERIC_WRITE;
		}

		if (EnumHasAnyFlags(flags, PlatformFileAccessFlags::Read)) {
			return GENERIC_READ;
		}

		if (EnumHasAnyFlags(flags, PlatformFileAccessFlags::Write)) {
			return GENERIC_WRITE;
		}

		ORION_NOT_IMPLEMENTED("unhandled PlatformFileAccessFlags case");
		return 0;
	}

	[[nodiscard]] static constexpr DWORD ToNativeAttributes(PlatformFileAccessFlags flags) noexcept
	{
		DWORD attributes     = FILE_ATTRIBUTE_NORMAL;
		Bool8 has_read_flag  = EnumHasAllFlags(flags, PlatformFileAccessFlags::Read);
		Bool8 has_write_flag = EnumHasAllFlags(flags, PlatformFileAccessFlags::Write);
		if (has_read_flag && !has_write_flag) {
			attributes |= FILE_ATTRIBUTE_READONLY;
		}
		return attributes;
	}

	Bool8 FileCreate(StringView path, PlatformFileAccessFlags flags) noexcept
	{
		ORION_ASSERT_DEBUG(path.Size() > 0);

		// NOTE: We need a small workaround here, as Windows opens a file immediately after its creation - we have to
		//       close it manually afterwards. Also, we should fail if the file already exists (to preserve consistent
		//       behavior across all platforms).
		CString native_path                       = SanitizePath(path);
		DWORD native_flags                        = ToNativeFlags(flags);
		DWORD native_attributes                   = ToNativeAttributes(flags);
		DWORD share_mode                          = 0UL;
		LPSECURITY_ATTRIBUTES security_attributes = nullptr;
		DWORD creation_disposition                = CREATE_NEW;
		HANDLE template_file                      = nullptr;
		if (HANDLE file_handle = CreateFile(native_path,
		                                    native_flags,
		                                    share_mode,
		                                    security_attributes,
		                                    creation_disposition,
		                                    native_attributes,
		                                    template_file);
		    file_handle != INVALID_HANDLE_VALUE) {
			CloseHandle(file_handle);
			return true;
		}

		return false;
	}

	Bool8 FileRemove(StringView path) noexcept
	{
		ORION_ASSERT_DEBUG(path.Size() > 0);
		CString native_path = SanitizePath(path);
		return DeleteFile(native_path) != 0;
	}

	Bool8 FileExists(StringView path) noexcept
	{
		ORION_ASSERT_DEBUG(path.Size() > 0);
		CString native_path = SanitizePath(path);
		DWORD attributes    = GetFileAttributes(native_path);
		return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
	}

	[[nodiscard]] static constexpr UInt64 WindowsToUnixTime(DWORD low, DWORD high) noexcept
	{
		ULARGE_INTEGER foo{
			.LowPart  = low,
			.HighPart = high,
		};
		return (foo.QuadPart - 116444736000000000) / 10000000;
	}

	PlatformFileStat StatFile(StringView path) noexcept
	{
		ORION_ASSERT_DEBUG(path.Size() > 0);

		WIN32_FIND_DATAA file_data;
		CString native_path = SanitizePath(path);
		HANDLE file_handle  = FindFirstFile(native_path, &file_data);
		ORION_ASSERT(file_handle != INVALID_HANDLE_VALUE,
		             "[Platform] Cannot stat the file ('{}'), because it does not exist.",
		             path);

		PlatformFileAccessFlags access_flags = !(file_data.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
		                                         ? PlatformFileAccessFlags::All
		                                         : PlatformFileAccessFlags::Read;

		ULARGE_INTEGER size_in_bytes{
			.LowPart  = file_data.nFileSizeLow,
			.HighPart = file_data.nFileSizeHigh,
		};

		FindClose(file_handle);

		return (PlatformFileStat){
			.file_name               = String(native_path),
			.size_in_bytes           = size_in_bytes.QuadPart,
			.unix_time_created       = WindowsToUnixTime(file_data.ftCreationTime.dwLowDateTime,  //
			                                             file_data.ftCreationTime.dwHighDateTime),
			.unix_time_last_modified = WindowsToUnixTime(file_data.ftLastWriteTime.dwLowDateTime,  //
			                                             file_data.ftLastWriteTime.dwHighDateTime),
			.unix_time_last_accessed = WindowsToUnixTime(file_data.ftLastAccessTime.dwLowDateTime,  //
			                                             file_data.ftLastAccessTime.dwHighDateTime),
			.access_flags            = access_flags,
		};
	}

	static constexpr void DoListFiles(Vector<PlatformFileStat>& file_stats,
	                                  StringView path,
	                                  PlatformListOption list_option) noexcept
	{
		ORION_ASSERT_DEBUG(path.Size() > 0);

		WIN32_FIND_DATA fd{};
		CString native_path = SanitizePath(path, StringView("/*"));
		HANDLE file_handle  = FindFirstFile(native_path, &fd);
		if (file_handle == INVALID_HANDLE_VALUE) {
			return;
		}

		do {
			if (fd.dwFileAttributes == INVALID_FILE_ATTRIBUTES) {
				continue;
			}

			StringView entry_name = StringView(fd.cFileName);
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
				if (entry_name == StringView(".") || entry_name == StringView("..")) {
					continue;
				}

				if (list_option == PlatformListOption::Recursive) {
					String path_buffer{};
					StringView sub_path = CombinePath(path_buffer, path, entry_name);
					DoListFiles(file_stats, sub_path, list_option);
				}
			}

			static constexpr DWORD k_possible_file_flags
			    = FILE_ATTRIBUTE_NORMAL | FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_REPARSE_POINT;
			if (BitFlagHasAnyFlags(fd.dwFileAttributes, k_possible_file_flags)) {
				PlatformFileAccessFlags access_flags = !(fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
				                                         ? PlatformFileAccessFlags::All
				                                         : PlatformFileAccessFlags::Read;

				ULARGE_INTEGER size_in_bytes{
					.LowPart  = fd.nFileSizeLow,
					.HighPart = fd.nFileSizeHigh,
				};

				String path_buffer{};
				StringView file_path = CombinePath(path_buffer, path, entry_name);
				file_stats.AddConstruct((PlatformFileStat){
					.file_name               = String(file_path.begin(), file_path.Size()),
					.size_in_bytes           = size_in_bytes.QuadPart,
					.unix_time_created       = WindowsToUnixTime(fd.ftCreationTime.dwLowDateTime,  //
					                                             fd.ftCreationTime.dwHighDateTime),
					.unix_time_last_modified = WindowsToUnixTime(fd.ftLastWriteTime.dwLowDateTime,  //
					                                             fd.ftLastWriteTime.dwHighDateTime),
					.unix_time_last_accessed = WindowsToUnixTime(fd.ftLastAccessTime.dwLowDateTime,  //
					                                             fd.ftLastAccessTime.dwHighDateTime),
					.access_flags            = access_flags,
				});
			}
		} while (FindNextFile(file_handle, &fd) != 0);

		FindClose(file_handle);
	}

	Vector<PlatformFileStat> ListFiles(StringView path, PlatformListOption list_option) noexcept
	{
		Vector<PlatformFileStat> result{};
		DoListFiles(result, path, list_option);
		return result;
	}

	Bool8 DirectoryCreate(StringView path) noexcept
	{
		ORION_ASSERT_DEBUG(path.Size() > 0);
		CString native_path = SanitizePath(path);
		return CreateDirectory(native_path, nullptr) != 0;
	}

	Bool8 DirectoryRemove(StringView path) noexcept
	{
		ORION_ASSERT_DEBUG(path.Size() > 0);
		CString native_path = SanitizePath(path);
		return RemoveDirectory(native_path) != 0;
	}

	Bool8 DirectoryExists(StringView path) noexcept
	{
		ORION_ASSERT_DEBUG(path.Size() > 0);

		CString native_path = SanitizePath(path);
		DWORD attributes    = GetFileAttributes(native_path);
		return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
	}

	static DWORD ThreadFunctionWrapper(void* user_data) noexcept
	{
		PlatformThreadHandle thread = static_cast<PlatformThreadHandle>(user_data);
		thread->function(user_data);
		return 0;
	}

	PlatformThreadHandle ThreadCreate(PlatformThreadFn thread_function, void* user_data) noexcept
	{
		ORION_ASSERT_DEBUG(thread_function.IsValid());

		PlatformThreadHandle thread = Memory::AllocateConstruct<PlatformThread>(platform_state.thread_allocator);
		if (!thread) [[unlikely]] {
			return nullptr;
		}

		thread->function           = Move(thread_function);
		thread->function_user_data = user_data;
		thread->handle             = CreateThread(nullptr, 0UL, ThreadFunctionWrapper, thread, 0UL, &thread->index);
		if (!thread->handle) {
			Memory::FreeDestruct<PlatformThread>(platform_state.thread_allocator, thread);
			return nullptr;
		}
		return thread;
	}

	void ThreadDestroy(PlatformThreadHandle thread) noexcept
	{
		if (!thread) {
			return;
		}

		if (thread->handle) {
			DWORD thread_exit_code = 0UL;
			GetExitCodeThread(thread->handle, &thread_exit_code);

			if (thread_exit_code == STILL_ACTIVE) {
				// NOTE: At this point there's no meaningful way to handle thread's termination failure, so let's just
				//       ignore it and assume we've succeeded.
				TerminateThread(thread->handle, ORION_EXIT_SUCCESS);
			}

			CloseHandle(thread->handle);
			thread->handle = nullptr;
		}

		thread->function           = nullptr;
		thread->function_user_data = nullptr;
		Memory::FreeDestruct<PlatformThread>(platform_state.thread_allocator, thread);
	}

	void ThreadJoin(PlatformThreadHandle thread) noexcept
	{
		if (thread && thread->handle) {
			WaitForSingleObject(thread->handle, INFINITE);
			CloseHandle(thread->handle);
			thread->handle = nullptr;
		}
	}

	void ThreadDetach(PlatformThreadHandle thread) noexcept
	{
		if (thread && thread->handle) {
			CloseHandle(thread->handle);
			thread->handle = nullptr;
		}
	}

	void ThreadSleep(UInt64 nanoseconds) noexcept
	{
		// 1. Attempt to sleep using the WaitableTimer...
		DWORD timer_flags        = CREATE_WAITABLE_TIMER_HIGH_RESOLUTION;
		DWORD timer_access_flags = TIMER_ALL_ACCESS;
		HANDLE waitable_timer    = CreateWaitableTimerExW(nullptr, nullptr, timer_flags, timer_access_flags);
		if (waitable_timer) {
			// NOTE: WinApi documentation states that waits are signaled in 100ns intervals.
			//       Also, relative interval is declared with negative units.
			// See: https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-setwaitabletimerex
			LARGE_INTEGER time_to_wait;
			time_to_wait.QuadPart = -(static_cast<LONGLONG>(nanoseconds) / 100);
			if (SetWaitableTimerEx(waitable_timer, &time_to_wait, 0, nullptr, nullptr, nullptr, 0) != 0) {
				WaitForSingleObject(waitable_timer, INFINITE);
			}

			CloseHandle(waitable_timer);
			return;
		}

		// 2. ...if that failed try to use WaitableEvent...
		// TODO(SandNoodle): Introduce unit conversion instead of hardcoding this magic number.
		DWORD wait_duration_milliseconds = static_cast<DWORD>(nanoseconds) * 1'000'000;

		DWORD event_flags        = 0;
		DWORD event_access_flags = EVENT_ALL_ACCESS;
		HANDLE waitable_event    = CreateEventExW(nullptr, nullptr, event_flags, event_access_flags);
		if (waitable_event) {
			WaitForSingleObjectEx(waitable_event, wait_duration_milliseconds, false);
			CloseHandle(waitable_timer);
			return;
		}

		// 3. ...and if that failed, use the plain old Sleep.
		timeBeginPeriod(platform_state.timer_period_resolution);
		Sleep(wait_duration_milliseconds);
		timeEndPeriod(platform_state.timer_period_resolution);
	}

	Bool8 ThreadSetAffinity(PlatformThreadHandle thread, USize affinity) noexcept
	{
		if (thread && thread->handle) {
			// TODO(SandNoodle): As stated by WINAPI documentation:
			//                   On a system with more than 64 processors, the affinity mask must specify processors in
			//                   the thread's current processor group.
			DWORD_PTR affinity_mask = affinity;
			DWORD_PTR result        = SetThreadAffinityMask(thread->handle, affinity_mask);
			return result > 0;
		}
		return false;
	}

	PlatformMutexHandle MutexCreate() noexcept
	{
		PlatformMutexHandle mutex = Memory::AllocateConstruct<PlatformMutex>(platform_state.mutex_allocator);
		if (!mutex) [[unlikely]] {
			return nullptr;
		}

		InitializeSRWLock(&mutex->handle);
		return mutex;
	}

	void MutexDestroy(PlatformMutexHandle mutex) noexcept
	{
		if (mutex) {
			Memory::FreeDestruct(platform_state.mutex_allocator, mutex);
			mutex = nullptr;
		}
	}

	Bool8 MutexLock(PlatformMutexHandle mutex) noexcept
	{
		if (mutex) {
			AcquireSRWLockExclusive(&mutex->handle);
			return true;
		}
		return false;
	}

	Bool8 MutexUnlock(PlatformMutexHandle mutex) noexcept
	{
		if (mutex) {
			ReleaseSRWLockExclusive(&mutex->handle);
			return true;
		}
		return false;
	}

	PlatformConditionVariableHandle ConditionVariableCreate() noexcept
	{
		PlatformConditionVariableHandle condition_variable
		    = Memory::AllocateConstruct<PlatformConditionVariable>(platform_state.condition_variable_allocator);
		if (!condition_variable) [[unlikely]] {
			return nullptr;
		}
		InitializeConditionVariable(&condition_variable->handle);
		return condition_variable;
	}

	void ConditionVariableDestroy(PlatformConditionVariableHandle condition_variable) noexcept
	{
		if (condition_variable) {
			Memory::FreeDestruct(platform_state.condition_variable_allocator, condition_variable);
			condition_variable = nullptr;
		}
	}

	void ConditionVariableNotifyOne(PlatformConditionVariableHandle condition_variable)
	{
		if (condition_variable) {
			WakeConditionVariable(&condition_variable->handle);
		}
	}

	void ConditionVariableNotifyAll(PlatformConditionVariableHandle condition_variable)
	{
		if (condition_variable) {
			WakeAllConditionVariable(&condition_variable->handle);
		}
	}

	Bool8 ConditionVariableWait(PlatformConditionVariableHandle condition_variable, PlatformMutexHandle mutex) noexcept
	{
		if (condition_variable && mutex) {
			return SleepConditionVariableSRW(&condition_variable->handle, &mutex->handle, INFINITE, 0) != 0;
		}
		return false;
	}

	Bool8 ConditionVariableWaitFor(PlatformConditionVariableHandle condition_variable,
	                               PlatformMutexHandle mutex,
	                               UInt64 nanoseconds) noexcept
	{
		if (condition_variable && mutex) {
			// TODO(SandNoodle): Introduce unit conversion instead of hardcoding this magic number.
			DWORD milliseconds = static_cast<DWORD>(nanoseconds) / 1'000'000;
			return SleepConditionVariableSRW(&condition_variable->handle, &mutex->handle, milliseconds, 0) != 0;
		}
		return false;
	}
}  // namespace Orion::Engine::Platform

#endif  // ORION_PLATFORM_WINDOWS
