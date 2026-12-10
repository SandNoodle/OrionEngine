#pragma once

#include "OrionEngine.h"

#include "Core/Assert.h"
#include "Core/Standard/Math/Limits.h"
#include "Core/Standard/Traits/FundamentalTypes.h"
#include "Platform/Memory.h"

namespace Orion::Engine
{
	/// @brief Concept that is satisfied for any type that can be usage as Bitset's storage.
	template <typename T>
	concept BitsetStorageKind = UnsignedIntegerKind<T>;

	/// @brief Represents a fixed-size sequence of N bits.
	/// @tparam N Amount of bits to store.
	/// @tparam T Type of the storage to use.
	template <USize N, BitsetStorageKind T = UInt8>
	class Bitset
	{
		public:
		using ThisType    = Bitset;
		using StorageType = T;
		using ValueType   = Bool8;
		using SizeType    = USize;

		static constexpr SizeType k_empty_slot_value = NumericLimits<StorageType>::Min();
		static constexpr SizeType k_full_slot_value  = NumericLimits<StorageType>::Max();

		private:
		static constexpr SizeType k_storage_slot_byte_size = sizeof(StorageType) * CHAR_BIT;
		static constexpr SizeType k_storage_slot_count = (N + k_storage_slot_byte_size - 1) / k_storage_slot_byte_size;

		private:
		StorageType _data[k_storage_slot_count]{};

		public:
		constexpr Bitset();
		constexpr Bitset(StorageType value);

		[[nodiscard]] ORION_FORCE_INLINE constexpr ValueType operator[](SizeType index) const noexcept;
		[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator==(const ThisType& other) const noexcept;
		[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator!=(const ThisType& other) const noexcept;

		/// @brief Returns (packed) values occupying the internal storage slot, i.e. effectively returns
		/// sizeof(StorageType) values at once.
		/// @param[IN, REQUIRED] slot_index Index of the slot to acquire.
		[[nodiscard]] ORION_FORCE_INLINE constexpr StorageType SlotValue(SizeType slot_index) const noexcept;

		/// @brief Sets every bit of the bitset with \p value.
		/// @param[IN, REQUIRED] value Value to set the bitset with (either 1 or 0).
		ORION_FORCE_INLINE constexpr void Fill(ValueType value) noexcept;

		/// @brief Sets every bit at a given \p index to \p value.
		/// @param[IN, REQUIRED] index Index of the bit to set.
		/// @param[IN, REQUIRED] value Value to set at the index (either 1 or 0).
		ORION_FORCE_INLINE constexpr void Set(SizeType index, ValueType value) noexcept;

		/// @brief Verifies if the bitset is empty, i.e. can store only 0 bits.
		[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 IsEmpty() const noexcept;

		/// @brief Returns the amount of bits that can be stored in this bitset.
		[[nodiscard]] ORION_FORCE_INLINE constexpr SizeType Size() const noexcept;

		/// @brief Returns the amount of storage 'slots' that this bitset uses to store.
		[[nodiscard]] ORION_FORCE_INLINE constexpr SizeType SlotCount() const noexcept;

		/// @brief Returns the amount of bytes that this bitset stores.
		[[nodiscard]] ORION_FORCE_INLINE constexpr SizeType ByteSize() const noexcept;
	};

	template <BitsetStorageKind T>
	class Bitset<0, T>
	{
		public:
		using ThisType    = Bitset;
		using StorageType = T;
		using ValueType   = Bool8;
		using SizeType    = USize;

		static constexpr SizeType k_empty_slot_value = NumericLimits<StorageType>::Min();
		static constexpr SizeType k_full_slot_value  = NumericLimits<StorageType>::Max();

		public:
		[[nodiscard]] ORION_FORCE_INLINE constexpr ValueType operator[](SizeType index) const noexcept
		{
			ORION_IGNORE_PARAM(index);
			return 0;
		}

		[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator==(const ThisType& other) const noexcept
		{
			ORION_IGNORE_PARAM(other);
			return true;
		}

		[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator!=(const ThisType& other) const noexcept
		{
			ORION_IGNORE_PARAM(other);
			return false;
		}

		/// @brief Returns (packed) values occupying the internal storage slot, i.e. effectively returns
		/// sizeof(StorageType) values at once.
		/// @param[IN, REQUIRED] slot_index Index of the slot to acquire.
		[[nodiscard]] ORION_FORCE_INLINE constexpr StorageType SlotValue(SizeType slot_index) const noexcept
		{
			ORION_IGNORE_PARAM(slot_index);
			return static_cast<StorageType>(0);
		}

		/// @brief Sets every bit of the bitset with \p value.
		/// @param[IN, REQUIRED] value Value to set the bitset with (either 1 or 0).
		ORION_FORCE_INLINE constexpr void Fill(ValueType value) noexcept
		{
			ORION_IGNORE_PARAM(value);
			// No-Op.
		}

		/// @brief Sets every bit at a given \p index to \p value.
		/// @param[IN, REQUIRED] index Index of the bit to set.
		/// @param[IN, REQUIRED] value Value to set at the index (either 1 or 0).
		ORION_FORCE_INLINE constexpr void Set(SizeType index, ValueType value) noexcept
		{
			ORION_IGNORE_PARAM(index);
			ORION_IGNORE_PARAM(value);
			// No-Op.
		}

		/// @brief Verifies if the bitset is empty, i.e. can store only 0 bits.
		[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 IsEmpty() const noexcept
		{
			return true;
		}

		/// @brief Returns the amount of bits that can be stored in this bitset.
		[[nodiscard]] ORION_FORCE_INLINE constexpr SizeType Size() const noexcept
		{
			return 0UL;
		}

		/// @brief Returns the amount of storage 'slots' that this bitset uses to store.
		[[nodiscard]] ORION_FORCE_INLINE constexpr SizeType SlotCount() const noexcept
		{
			return 0UL;
		}

		/// @brief Returns the amount of bytes that this bitset stores.
		[[nodiscard]] ORION_FORCE_INLINE constexpr SizeType ByteSize() const noexcept
		{
			return 0UL;
		}
	};

	// -- Implementation.
	template <USize N, BitsetStorageKind T>
	constexpr Bitset<N, T>::Bitset()
	{
		if constexpr (N > 0) {
			Platform::MemoryZero(_data, ByteSize());
		}
	}

	template <USize N, BitsetStorageKind T>
	constexpr Bitset<N, T>::Bitset(StorageType value)
	{
		if constexpr (N > 0) {
			_data[0] = value;
		}
	}

	template <USize N, BitsetStorageKind T>
	constexpr auto Bitset<N, T>::operator[](SizeType index) const noexcept -> ValueType
	{
		ORION_ASSERT_DEBUG_SLOW(index < N);
		SizeType slot_index = index / k_storage_slot_byte_size;
		SizeType bit_index  = index % k_storage_slot_byte_size;
		SizeType slot_mask  = StorageType(1) << bit_index;
		return (_data[slot_index] & slot_mask) != static_cast<StorageType>(0);
	}

	template <USize N, BitsetStorageKind T>
	constexpr auto Bitset<N, T>::operator==(const ThisType& other) const noexcept -> Bool8
	{
		if (N == 0) [[unlikely]] {
			return true;
		}

		return Platform::MemoryCompare(_data, other._data, ByteSize()) == 0;
	}

	template <USize N, BitsetStorageKind T>
	constexpr auto Bitset<N, T>::operator!=(const ThisType& other) const noexcept -> Bool8
	{
		return !(*this == other);
	}

	template <USize N, BitsetStorageKind T>
	constexpr auto Bitset<N, T>::SlotValue(SizeType slot_index) const noexcept -> StorageType
	{
		ORION_ASSERT_DEBUG_SLOW(slot_index < k_storage_slot_count);
		return _data[slot_index];
	}

	template <USize N, BitsetStorageKind T>
	constexpr auto Bitset<N, T>::Fill(ValueType value) noexcept -> void
	{
		StorageType k_fill_mask = value ? NumericLimits<StorageType>::Max() : NumericLimits<StorageType>::Min();

		for (SizeType index = 0; index < k_storage_slot_count; ++index) {
			_data[index] = k_fill_mask;
		}
	}
	template <USize N, BitsetStorageKind T>
	constexpr auto Bitset<N, T>::Set(SizeType index, ValueType value) noexcept -> void
	{
		ORION_ASSERT_DEBUG_SLOW(index < N);
		SizeType slot_index = index / k_storage_slot_byte_size;
		SizeType bit_index  = index % k_storage_slot_byte_size;
		SizeType slot_mask  = StorageType(1) << bit_index;
		if (value) {
			_data[slot_index] |= slot_mask;
		} else {
			_data[slot_index] &= ~slot_mask;
		}
	}

	template <USize N, BitsetStorageKind T>
	constexpr auto Bitset<N, T>::IsEmpty() const noexcept -> Bool8
	{
		return N == 0;
	}

	template <USize N, BitsetStorageKind T>
	constexpr auto Bitset<N, T>::Size() const noexcept -> SizeType
	{
		return N;
	}

	template <USize N, BitsetStorageKind T>
	constexpr auto Bitset<N, T>::SlotCount() const noexcept -> SizeType
	{
		return k_storage_slot_count;
	}

	template <USize N, BitsetStorageKind T>
	constexpr auto Bitset<N, T>::ByteSize() const noexcept -> SizeType
	{
		return k_storage_slot_count * sizeof(StorageType);
	}
}  // namespace Orion::Engine
