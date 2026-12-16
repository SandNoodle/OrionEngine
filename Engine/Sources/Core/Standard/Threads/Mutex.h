#pragma once

#include "OrionEngine.h"

#include "Core/Standard/Traits/TypeComparison.h"
#include "Platform/Platform.h"

namespace Orion::Engine::Thread
{
	/// @brief Concept that is satisfied by mutex types.
	template <typename T>
	concept MutexKind = requires(T t) {
		{ t.Lock() } -> Traits::SameAs<Bool8>;
		{ t.TryLock() } -> Traits::SameAs<Bool8>;
		{ t.Unlock() } -> Traits::SameAs<Bool8>;
	};

	/// @brief Represents a synchronization primitive that can be used to protect shared data from being simultaneously
	/// accessed by multiple threads.
	class Mutex
	{
		public:
		using ThisType = Mutex;

		private:
		Platform::PlatformMutexHandle _mutex_handle{ nullptr };

		public:
		Mutex() noexcept;
		Mutex(const ThisType&) = delete;
		Mutex(ThisType&&)      = delete;
		~Mutex() noexcept;

		Mutex& operator=(const ThisType&) = delete;
		Mutex& operator=(ThisType&&)      = delete;

		/// @brief Locks the mutex, while blocking the calling thread until the call succeeds.
		/// @return Returns true if the operation succeeded, false otherwise.
		[[nodiscard]] Bool8 Lock() noexcept;

		/// @brief Attempts to lock the mutex, while NOT blocking the calling thread.
		/// @return Returns true if mutex was locked successfully, false if the operation failed OR mutex was already
		/// locked.
		[[nodiscard]] Bool8 TryLock() noexcept;

		/// @brief Unlocks the mutex.
		/// @return Returns true if the operation succeeded, false otherwise.
		[[nodiscard]] Bool8 Unlock() noexcept;
	};
	static_assert(MutexKind<Mutex>, "Mutex does not meet requirements of being a valid Mutex.");
}  // namespace Orion::Engine::Thread
