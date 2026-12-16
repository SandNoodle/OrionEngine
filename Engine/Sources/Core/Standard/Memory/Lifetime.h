#pragma once

#include "OrionEngine.h"

#include "Core/Assert.h"
#include "Core/Standard/Traits/TypeProperties.h"
#include "Core/Standard/Utility/MoveAndForward.h"
#include "Platform/Memory.h"

namespace Orion::Engine::Memory
{
	/// @brief Default constructs \p count into a memory, effectively begins C++' lifetime for these elements.
	/// @param[IN, REQUIRED] dst Destination address to where copy the elements.
	/// @param[IN, REQUIRED] count Number of elements to construct.
	///@{
	template <typename ItemType, typename SizeType = USize>
		requires(sizeof(ItemType) > 0 && Traits::IsZeroConstructible<ItemType>)
	ORION_FORCE_INLINE void DefaultConstructItems(ItemType* dst, SizeType count) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(dst);
		if (count) {
			Platform::MemorySet(dst, 0, sizeof(ItemType) * count);
		}
	}
	template <typename ItemType, typename SizeType = USize>
		requires(sizeof(ItemType) > 0 && !Traits::IsZeroConstructible<ItemType>)
	ORION_FORCE_INLINE void DefaultConstructItems(ItemType* dst, SizeType count) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(dst);
		while (count--) {
			::new (static_cast<void*>(dst)) ItemType();
			++dst;
		}
	}
	///@}

	/// @brief Constructs \p count elements into a memory, effectively begins C++'s lifetime for these elements.
	/// @param[IN, REQUIRED] dst Destination address to where copy the elements.
	/// @param[IN, REQUIRED] src Source address of the first element to pass.
	/// @param[IN, REQUIRED] count Number of elements to copy from \p src.
	///@{
	template <typename SourceItemType, typename DestinationItemType = SourceItemType, typename SizeType = USize>
		requires(sizeof(SourceItemType) > 0 && sizeof(DestinationItemType) > 0
	             && !Traits::IsTriviallyConstructible<DestinationItemType>)
	ORION_FORCE_INLINE void ConstructItems(DestinationItemType* dst, const SourceItemType* src, SizeType count) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(src);
		ORION_ASSERT_DEBUG_SLOW(dst);
		while (count--) {
			::new (static_cast<void*>(dst)) DestinationItemType(*src);
			++src;
			++dst;
		}
	}
	template <typename SourceItemType, typename DestinationItemType = SourceItemType, typename SizeType = USize>
		requires(sizeof(SourceItemType) > 0 && sizeof(DestinationItemType) > 0
	             && Traits::IsTriviallyConstructible<DestinationItemType>)
	ORION_FORCE_INLINE void ConstructItems(DestinationItemType* dst, const SourceItemType* src, SizeType count) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(src);
		ORION_ASSERT_DEBUG_SLOW(dst);
		if (count) {
			Platform::MemoryCopy(dst, src, sizeof(SourceItemType) * count);
		}
	}
	///@}

	/// @brief Constructs a given element into a memory, effectively begins C++'s lifetime for it.
	/// @param[IN, REQUIRED] dst Destination address where the element will be constructed.
	/// @param[IN, REQUIRED] item Element to construct.
	/// @{
	template <typename SourceItemType, typename DestinationItemType = SourceItemType, typename SizeType = USize>
	ORION_FORCE_INLINE void ConstructItem(DestinationItemType* dst, const SourceItemType& item) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(dst);
		if (Traits::IsTriviallyConstructible<DestinationItemType>) {
			Platform::MemoryCopy(dst, &item, sizeof(SourceItemType));
		} else {
			::new (static_cast<void*>(dst)) DestinationItemType(item);
		}
	}
	template <typename SourceItemType, typename DestinationItemType = SourceItemType, typename SizeType = USize>
	ORION_FORCE_INLINE void ConstructItem(DestinationItemType* dst, SourceItemType&& item) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(dst);
		if (Traits::IsTriviallyConstructible<DestinationItemType>) {
			Platform::MemoryCopy(dst, &item, sizeof(SourceItemType));
		} else {
			::new (static_cast<void*>(dst)) DestinationItemType(Move(item));
		}
	}
	/// @}

	/// @brief Constructs a given element from \p args into a memory, effectively begins C++'s lifetime for it.
	/// @param[IN, REQUIRED] dst Destination address where the element will be constructed.
	/// @param[IN, OPTIONAL] args Variadic list of arguments used for constructing the element.
	template <typename ItemType, typename... Args>
	ORION_FORCE_INLINE void ConstructItemByArgs(ItemType* dst, Args&&... args)
	{
		ORION_ASSERT_DEBUG_SLOW(dst);
		::new (static_cast<void*>(dst)) ItemType(Forward<Args>(args)...);
	}

	/// @brief Destructs \p count of elements from a given memory region, effectively ends C++'s lifetime for them.
	/// @param[IN, REQUIRED] src Address where to the elements will be destroyed.
	/// @param[IN, REQUIRED] count Number of elements to destroy.
	template <typename ItemType, typename SizeType>
		requires(sizeof(ItemType) > 0)
	ORION_FORCE_INLINE void DestructItems(ItemType* src, SizeType count) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(src);
		if (!Traits::IsTriviallyDestructible<ItemType>) {
			while (count--) {
				src->ItemType::~ItemType();
				++src;
			}
		}
	}
}  // namespace Orion::Engine::Memory
