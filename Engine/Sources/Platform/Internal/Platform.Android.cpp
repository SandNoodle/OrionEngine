#if defined(ORION_PLATFORM_ANDROID)
#include "Platform/Platform.h"

#include "Core/Assert.h"

namespace Orion::Engine::Platform
{
	PlatformInfo GetPlatformInfo() noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	Bool8 FileCreate([[maybe_unused]] StringView path, [[maybe_unused]] PlatformFileAccessFlags flags) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	Bool8 FileRemove([[maybe_unused]] StringView path) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	Bool8 FileExists([[maybe_unused]] StringView path) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	PlatformFileStat StatFile([[maybe_unused]] StringView path) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	Vector<PlatformFileStat> ListFiles([[maybe_unused]] StringView path,
	                                   [[maybe_unused]] PlatformListOption list_option) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	Bool8 DirectoryCreate([[maybe_unused]] StringView path) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	Bool8 DirectoryRemove([[maybe_unused]] StringView path) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	Bool8 DirectoryExists([[maybe_unused]] StringView path) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}
	PlatformThreadHandle ThreadCreate([[maybe_unused]] PlatformThreadFn thread_function,
	                                  [[maybe_unused]] void* user_data) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	void ThreadDestroy([[maybe_unused]] PlatformThreadHandle thread) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	void ThreadJoin([[maybe_unused]] PlatformThreadHandle thread) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	void ThreadDetach([[maybe_unused]] PlatformThreadHandle thread) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	Bool8 ThreadSetAffinity([[maybe_unused]] PlatformThreadHandle thread, [[maybe_unused]] USize affinity) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}
}  // namespace Orion::Engine::Platform

#endif
