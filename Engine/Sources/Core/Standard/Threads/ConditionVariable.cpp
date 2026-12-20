#include "Core/Standard/Threads/ConditionVariable.h"

#include "Core/Assert.h"

namespace Orion::Engine::Thread
{
	ConditionVariable::ConditionVariable()
	{
		Platform::PlatformConditionVariableHandle condition_variable_handle = Platform::ConditionVariableCreate();
		ORION_ASSERT_DEBUG_SLOW(condition_variable_handle);
		_condition_variable_handle = condition_variable_handle;
	}

	ConditionVariable::~ConditionVariable()
	{
		Platform::ConditionVariableDestroy(_condition_variable_handle);
		_condition_variable_handle = nullptr;
	}

	void ConditionVariable::NotifyOne() noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(_condition_variable_handle);
		Platform::ConditionVariableNotifyOne(_condition_variable_handle);
	}

	void ConditionVariable::NotifyAll() noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(_condition_variable_handle);
		Platform::ConditionVariableNotifyAll(_condition_variable_handle);
	}

	Bool8 ConditionVariable::Wait(UniqueLock<Mutex>& lock) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(_condition_variable_handle);
		Mutex* mutex = lock.Mutex();
		ORION_ASSERT_DEBUG_SLOW(mutex);
		return Platform::ConditionVariableWait(_condition_variable_handle, mutex->NativeHandle());
	}

	Bool8 ConditionVariable::WaitFor(UniqueLock<Mutex>& lock, UInt64 nanoseconds) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(_condition_variable_handle);
		Mutex* mutex = lock.Mutex();
		ORION_ASSERT_DEBUG_SLOW(mutex);
		return Platform::ConditionVariableWaitFor(_condition_variable_handle, mutex->NativeHandle(), nanoseconds);
	}
}  // namespace Orion::Engine::Thread
