#pragma once

#include "OrionEngine.h"

#include "Core/Standard/Threads/Mutex.h"
#include "Platform/Platform.h"

namespace Orion::Engine::Thread
{
	/// @brief Represents a synchronization primitive that can be used together with a Mutex to block one or more
	/// threads until condition is (modified and) signaled (by another thread).
	class ConditionVariable
	{
		public:
		using ThisType = ConditionVariable;

		private:
		Platform::PlatformConditionVariableHandle _condition_variable_handle;

		public:
		ConditionVariable();
		ConditionVariable(const ThisType&) = delete;
		ConditionVariable(ThisType&&)      = delete;
		~ConditionVariable();

		ConditionVariable& operator=(const ThisType&) = delete;
		ConditionVariable& operator=(ThisType&&)      = delete;

		/// @brief Notifies one waiting thread, i.e. unblocks one waiting thread.
		void NotifyOne() noexcept;

		/// @brief Notifies all waiting threads, i.e. unblocks all waiting threads.
		void NotifyAll() noexcept;

		/// @brief Blocks the current thread (indefinitely) until ConditionVariable is signaled.
		/// @param[IN, REQUIRED] lock Lock to be locked by the calling thread.
		/// @return Returns true if the operation succeeded, false otherwise.
		Bool8 Wait(UniqueLock<Mutex>& lock) noexcept;

		/// @brief Blocks the current thread (with timeout) until ConditionVariable is signaled or the timeout occurs.
		/// @param[IN, REQUIRED] lock Lock to be locked by the calling thread.
		/// @param[IN, REQUIRED] nanoseconds Duration of the wait.
		/// @return Returns true if the operation succeeded, false otherwise (i.e. timeout occurred).
		Bool8 WaitFor(UniqueLock<Mutex>& lock, UInt64 nanoseconds) noexcept;
	};
}  // namespace Orion::Engine::Thread
