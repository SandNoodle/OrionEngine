#pragma once

#include "OrionEngine.h"

#include "Core/Standard/Memory/Allocators/Allocator.h"
#include "Core/Standard/Utility/MathUtils.h"
#include "Platform/Memory.h"

namespace Orion::Engine::Memory
{
	/// @brief PlatformAllocator is a stateless allocator, which allocates and deallocates memory by requesting it from
	/// the underlying platform.
	///
	/// @important Underlying platform APIs calls make this allocator a *very* expensive in terms of performance
	/// (compared to the other ones). Realistically, this allocator should be used sparingly.
	class PlatformAllocator
	{
		public:
		using SizeType = USize;

		public:
		[[nodiscard]] ORION_FORCE_INLINE constexpr void* Allocate(SizeType size_in_bytes,
		                                                          SizeType alignment
		                                                          = ORION_MEMORY_DEFAULT_ALIGNMENT) noexcept;
		ORION_FORCE_INLINE constexpr void Free(void* ptr) noexcept;
		ORION_FORCE_INLINE constexpr void FreeAll() noexcept;
	};
	static_assert(AllocatorKind<PlatformAllocator>,
	              "PlatformAllocator does not meet the requirements of being an Allocator.");

	// -- Implementation.
	constexpr auto PlatformAllocator::Allocate(SizeType size_in_bytes, [[maybe_unused]] SizeType alignment) noexcept
		-> void*
	{
		// TODO(SandNoodle): Alignment based allocation.
		ORION_ASSERT_DEBUG(IsPowerOfTwo(alignment), "Alignment must be a power of two.");
		return Platform::MemoryAllocate(size_in_bytes);
	}

	ORION_FORCE_INLINE constexpr auto PlatformAllocator::Free(void* ptr) noexcept -> void
	{
		Platform::MemoryFree(ptr);
	}

	ORION_FORCE_INLINE constexpr auto PlatformAllocator::FreeAll() noexcept -> void
	{
		// Explicitly nothing - this allocator does not hold any state.
	}

}  // namespace Orion::Engine::Memory
