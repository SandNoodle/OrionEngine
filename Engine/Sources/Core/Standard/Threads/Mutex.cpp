#include "Core/Standard/Threads/Mutex.h"

namespace Orion::Engine::Thread
{
	Mutex::Mutex() noexcept
	{
		Platform::PlatformMutexHandle mutex_handle = Platform::MutexCreate();
		ORION_ASSERT_DEBUG(mutex_handle);
		_mutex_handle = mutex_handle;
	}

	Mutex::~Mutex() noexcept
	{
		Platform::MutexDestroy(_mutex_handle);
		_mutex_handle = nullptr;
	}

	Bool8 Mutex::Lock() noexcept
	{
		return Platform::MutexLock(_mutex_handle);
	}

	Bool8 Mutex::TryLock() noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	Bool8 Mutex::Unlock() noexcept
	{
		return Platform::MutexUnlock(_mutex_handle);
	}

	Platform::PlatformMutexHandle Mutex::NativeHandle() noexcept
	{
		return _mutex_handle;
	}
}  // namespace Orion::Engine::Thread
