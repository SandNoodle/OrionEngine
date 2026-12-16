#pragma once

#include "OrionEngine.h"

#include "Core/Assert.h"
#include "Core/Standard/Memory/Lifetime.h"
#include "Core/Standard/Traits/TypeComparison.h"
#include "Core/Standard/Utility/MoveAndForward.h"

namespace Orion::Engine::Memory
{
	/// @brief Concept that is satisfied by a type that meets the requirements of being a Memory Allocator.
	template <typename T>
	concept AllocatorKind = requires(T allocator, USize size_in_bytes, USize alignment, void* ptr) {
		{ allocator.Allocate(size_in_bytes, alignment) } -> Traits::SameAs<void*>;
		{ allocator.Free(ptr) } -> Traits::SameAs<void>;
		{ allocator.FreeAll() } -> Traits::SameAs<void>;
	};

	/// @brief Helper function that performs type-sized allocation fo a single element.
	/// @tparam T (sizeof) Type to be allocated.
	/// @param[IN, REQUIRED] allocator Allocator which will perform the allocation.
	/// @param[IN, OPTIONAL] alignment Alignment to use.
	template <typename T, typename SizeType = USize>
	[[nodiscard]] ORION_FORCE_INLINE constexpr T* Allocate(AllocatorKind auto& allocator,
	                                                       SizeType alignment = alignof(T))
	{
		return static_cast<T*>(allocator.Allocate(sizeof(T), alignment));
	}

	template <typename T, typename... Args>
	[[nodiscard]] ORION_FORCE_INLINE constexpr T* AllocateConstruct(AllocatorKind auto& allocator, Args&&... args)
	{
		T* ptr = Allocate<T>(allocator);
		if (ptr) [[likely]] {
			Memory::ConstructItemByArgs(ptr, Forward<Args>(args)...);
		}
		return ptr;
	}

	/// @brief Helper function that performs type-sized allocation of \p count elements.
	/// @tparam T (sizeof) Type to be allocated.
	/// @param[IN, REQUIRED] allocator Allocator which will perform the allocation.
	/// @param[IN, REQUIRED] count Amount of the elements to allocate.
	/// @param[IN, OPTIONAL] alignment Alignment of a single element.
	template <typename T, typename SizeType = USize>
	[[nodiscard]] ORION_FORCE_INLINE constexpr T* AllocateCount(AllocatorKind auto& allocator,
	                                                            SizeType count,
	                                                            SizeType alignment = alignof(T)) noexcept
	{
		return static_cast<T*>(allocator.Allocate(sizeof(T) * count, alignment));
	}

	/// @brief Helper function that performs type-sized free of an allocated memory region.
	/// @tparam T (sizeof) Type to be freed.
	/// @param[IN, REQUIRED] allocator Allocator which will perform the deallocation.
	/// @param[IN, REQUIRED] ptr Pointer to a memory region to be freed.
	template <typename T>
	ORION_FORCE_INLINE constexpr void Free(AllocatorKind auto& allocator, T* ptr)
	{
		allocator.Free(ptr);
	}

	/// @brief Helper function that calls type's destructor and frees type-sized allocated memory region.
	/// @tparam T (sizeof) Type to be freed.
	/// @param[IN, REQUIRED] allocator Allocator which will perform the deallocation.
	/// @param[IN, REQUIRED] ptr Pointer to a memory region to be freed.
	template <typename T>
	ORION_FORCE_INLINE constexpr void FreeDestruct(AllocatorKind auto& allocator, T* ptr)
	{
		ORION_ASSERT_DEBUG(ptr);
		Memory::DestructItems(ptr, 1);
		Free(allocator, ptr);
	}

}  // namespace Orion::Engine::Memory
