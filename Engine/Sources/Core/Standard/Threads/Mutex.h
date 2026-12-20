#pragma once

#include "OrionEngine.h"

#include "Core/Standard/Traits/TypeComparison.h"
#include "Core/Standard/Utility/Swap.h"
#include "Platform/Platform.h"

namespace Orion::Engine::Thread
{
	/// @brief Concept that is satisfied by mutex types.
	template <typename T>
	concept MutexKind = requires(T t) {
		{ t.Lock() } -> Traits::SameAs<Bool8>;
		{ t.TryLock() } -> Traits::SameAs<Bool8>;
		{ t.Unlock() } -> Traits::SameAs<Bool8>;
		{ t.NativeHandle() } -> Traits::SameAs<Platform::PlatformMutexHandle>;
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

		/// @brief Returns handle to the platform's underlying mutex.
		[[nodiscard]] Platform::PlatformMutexHandle NativeHandle() noexcept;
	};
	static_assert(MutexKind<Mutex>, "Mutex does not meet requirements of being a valid Mutex.");

	/// @brief Represents a general-purpose mutex ownership wrapper allowing deferred locking.
	/// @tparam T Type of the Mutex to be associated with lock.
	template <MutexKind T>
	class UniqueLock
	{
		public:
		using ThisType  = UniqueLock;
		using MutexType = T;

		private:
		MutexType* _mutex{ nullptr };
		Bool8 _is_owned{ false };

		public:
		UniqueLock() noexcept;
		UniqueLock(MutexType& mutex) noexcept;
		UniqueLock(const ThisType&) noexcept = delete;
		UniqueLock(ThisType&&) noexcept;
		~UniqueLock() noexcept;

		UniqueLock& operator=(const ThisType&) noexcept = delete;
		UniqueLock& operator=(ThisType&&) noexcept;

		/// @brief Locks the associated mutex. Effectively calls mutex->Lock().
		[[nodiscard]] ORION_FORCE_INLINE Bool8 Lock() noexcept;

		/// @brief Attempts to lock the associated mutex. Effectively calls mutex->TryLock().
		[[nodiscard]] ORION_FORCE_INLINE Bool8 TryLock() noexcept;

		/// @brief Unlocks the associated mutex. Effectively calls mutex->Unlock().
		[[nodiscard]] ORION_FORCE_INLINE Bool8 Unlock() noexcept;

		/// @brief Checks if the associated mutex is locked.
		[[nodiscard]] ORION_FORCE_INLINE Bool8 IsLocked() const noexcept;

		/// @brief Returns pointer to the associated mutex, or a nullptr if there's no associated mutex.
		[[nodiscard]] ORION_FORCE_INLINE MutexType* Mutex() const noexcept;
	};

	// -- Implementation.
	template <MutexKind T>
	UniqueLock<T>::UniqueLock() noexcept : _mutex(nullptr), _is_owned(false)
	{
	}

	template <MutexKind T>
	UniqueLock<T>::UniqueLock(MutexType& mutex) noexcept : _mutex(&mutex), _is_owned(false)
	{
	}

	template <MutexKind T>
	UniqueLock<T>::UniqueLock(ThisType&& other) noexcept : _mutex(other._mutex), _is_owned(other._is_owned)
	{
		other._mutex    = nullptr;
		other._is_owned = false;
	}

	template <MutexKind T>
	UniqueLock<T>::~UniqueLock() noexcept
	{
	}

	template <MutexKind T>
	auto UniqueLock<T>::operator=(ThisType&& other) noexcept -> ThisType&
	{
		if (this != &other) {
			Swap(_mutex, other._mutex);
			Swap(_is_owned, other._is_owned);
		}
		return *this;
	}

	template <MutexKind T>
	auto UniqueLock<T>::Lock() noexcept -> Bool8
	{
		ORION_ASSERT_DEBUG_SLOW(_mutex);
		return _mutex->Lock();
	}

	template <MutexKind T>
	auto UniqueLock<T>::TryLock() noexcept -> Bool8
	{
		ORION_ASSERT_DEBUG_SLOW(_mutex);
		return _mutex->TryLock();
	}

	template <MutexKind T>
	auto UniqueLock<T>::Unlock() noexcept -> Bool8
	{
		ORION_ASSERT_DEBUG_SLOW(_mutex);
		return _mutex->Unlock();
	}

	template <MutexKind T>
	auto UniqueLock<T>::IsLocked() const noexcept -> Bool8
	{
		return _mutex && _is_owned;
	}

	template <MutexKind T>
	auto UniqueLock<T>::Mutex() const noexcept -> MutexType*
	{
		return _mutex;
	}
}  // namespace Orion::Engine::Thread
