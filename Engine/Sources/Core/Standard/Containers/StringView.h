#pragma once

#include "OrionEngine.h"

#include "Core/Assert.h"
#include "Core/Standard/Algorithms/Hash.h"
#include "Core/Standard/Containers/Detail/StringFwd.h"
#include "Core/Standard/Math/Limits.h"
#include "Core/Standard/Math/Math.h"
#include "Core/Standard/Utility/StringUtils.h"
#include "Platform/Memory.h"

namespace Orion::Engine
{
	namespace Internal
	{
		/// @brief StringView is a class that enables lightweight view into some sequence of the characters (in a given
		/// encoding).
		/// @tparam T (Assumed) encoding used by the underlying string.
		template <StringEncoding T>
		class StringViewBase
		{
			public:
			using ThisType           = StringViewBase;
			using TraitType          = StringTraits<T>;
			using CharType           = TraitType::CharType;
			using WideCharType       = TraitType::WideCharType;
			using ValueType          = CharType;
			using SizeType           = USize;
			using PointerType        = ValueType*;
			using ConstPointerType   = const ValueType*;
			using ReferenceType      = ValueType&;
			using ConstReferenceType = const ValueType&;
			using HashType           = UInt64;

			static constexpr SizeType k_invalid_index = NumericLimits<SizeType>::Max();

			private:
			ConstPointerType _data{ nullptr };
			SizeType _size{ 0UL };

			public:
			ORION_FORCE_INLINE constexpr explicit StringViewBase() = default;
			ORION_FORCE_INLINE constexpr explicit StringViewBase(CString str) noexcept;
			ORION_FORCE_INLINE constexpr explicit StringViewBase(ConstPointerType data, SizeType size) noexcept;
			ORION_FORCE_INLINE constexpr explicit StringViewBase(ConstPointerType begin, ConstPointerType end) noexcept;

			[[nodiscard]] ORION_FORCE_INLINE constexpr ReferenceType operator[](SizeType index) noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr ConstReferenceType operator[](SizeType index) const noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator==(const ThisType& other) const noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator!=(const ThisType& other) const noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator<(const ThisType& other) const noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator<=(const ThisType& other) const noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator>(const ThisType& other) const noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator>=(const ThisType& other) const noexcept;

			/// @brief Creates new StringView of some range [\p begin, \p end] from this one.
			/// @param[IN, REQUIRED] begin Start index of the subview (inclusive).
			/// @param[IN, REQUIRED] end End index of the subview (inclusive).
			/// @{
			[[nodiscard]] ORION_FORCE_INLINE constexpr ThisType SubView(SizeType begin, SizeType end) noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr ThisType SubView(SizeType begin, SizeType end) const noexcept;
			/// @}

			[[nodiscard]] ORION_FORCE_INLINE constexpr ReferenceType Front() noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr ConstReferenceType Front() const noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr ReferenceType Back() noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr ConstReferenceType Back() const noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr PointerType Data() noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr ConstPointerType Data() const noexcept;

			/// @brief Iterates over the StringView and returns the index into the first occurrence of the sub-string
			/// (if it exists; if not - returns k_invalid_index).
			[[nodiscard]] constexpr SizeType Find(ThisType view, SizeType start_index = 0UL) const noexcept;

			/// @brief Returns the Hash value of the StringView.
			[[nodiscard]] ORION_FORCE_INLINE constexpr HashType Hash() const noexcept;

			/// @brief Verifies if the container is empty, i.e. can store only 0 elements.
			[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 IsEmpty() const noexcept;

			/// @brief Returns the amount of elements that can be stored in this container.
			[[nodiscard]] ORION_FORCE_INLINE constexpr SizeType Size() const noexcept;

			/// @brief Returns the amount of bytes that this container stores.
			[[nodiscard]] ORION_FORCE_INLINE constexpr SizeType ByteSize() const noexcept;

			public:
			// NOLINTBEGIN(readability-identifier-naming)
			/// @brief Required overload for the C++'s for range loops.
			///@{
			[[nodiscard]] ORION_FORCE_INLINE constexpr ConstPointerType begin() const noexcept;
			[[nodiscard]] ORION_FORCE_INLINE constexpr ConstPointerType end() const noexcept;
			///@}
			// NOLINTEND(readability-identifier-naming)

			private:
			[[nodiscard]] constexpr Int32 DoCompare(const ThisType& other) const noexcept;
		};
	}  // namespace Internal

	// -- Type aliases.
	using StringView      = Internal::StringViewBase<Internal::StringEncoding::ANSI>;
	using StringViewUTF8  = Internal::StringViewBase<Internal::StringEncoding::UTF8>;
	using StringViewUTF16 = Internal::StringViewBase<Internal::StringEncoding::UTF16>;
	using StringViewUTF32 = Internal::StringViewBase<Internal::StringEncoding::UTF32>;

	// -- Hash.
	namespace Algorithm
	{
#define ORION_STRINGVIEW_HASH(type)                   \
	template <>                                       \
	struct Hash<type>                                 \
	{                                                 \
		public:                                       \
		using ValueType = type;                       \
		using SizeType  = USize;                      \
                                                      \
		public:                                       \
		SizeType operator()(const ValueType& v) const \
		{                                             \
			return v.Hash();                          \
		}                                             \
	};

		ORION_STRINGVIEW_HASH(StringView);
		ORION_STRINGVIEW_HASH(StringViewUTF8);
		ORION_STRINGVIEW_HASH(StringViewUTF16);
		ORION_STRINGVIEW_HASH(StringViewUTF32);
#undef ORION_STRINGVIEW_HASH
	}  // namespace Algorithm

	// -- Implementation.
	namespace Internal
	{
		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr StringViewBase<T>::StringViewBase(CString str) noexcept
			: _data(reinterpret_cast<ConstPointerType>(str)), _size(StringLength<T>(str))
		{
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr StringViewBase<T>::StringViewBase(ConstPointerType data, SizeType size) noexcept
			: _data(data), _size(size)
		{
		}
		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr StringViewBase<T>::StringViewBase(ConstPointerType begin,
		                                                               ConstPointerType end) noexcept
			: _data(begin), _size(static_cast<SizeType>(end - begin))
		{
			ORION_ASSERT_DEBUG_SLOW(begin);
			ORION_ASSERT_DEBUG_SLOW(end);
			ORION_ASSERT_DEBUG_SLOW(begin <= end);
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::SubView(SizeType begin, SizeType end) noexcept -> ThisType
		{
			ORION_ASSERT_DEBUG_SLOW(_data);
			ORION_ASSERT_DEBUG_SLOW(begin < _size);
			ORION_ASSERT_DEBUG_SLOW(end <= _size);
			ORION_ASSERT_DEBUG_SLOW(begin <= end);
			return ThisType{ _data + begin, _data + end };
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::SubView(SizeType begin, SizeType end) const noexcept
			-> ThisType
		{
			ORION_ASSERT_DEBUG_SLOW(_data);
			ORION_ASSERT_DEBUG_SLOW(begin < _size);
			ORION_ASSERT_DEBUG_SLOW(end <= _size);
			ORION_ASSERT_DEBUG_SLOW(begin <= end);
			return ThisType{ _data + begin, _data + end };
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::Front() noexcept -> ReferenceType
		{
			ORION_ASSERT_DEBUG_SLOW(_data);
			return *_data;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::Front() const noexcept -> ConstReferenceType
		{
			ORION_ASSERT_DEBUG_SLOW(_data);
			return *_data;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::Back() noexcept -> ReferenceType
		{
			ORION_ASSERT_DEBUG_SLOW(_data);
			return *_data[_size - 1];
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::Back() const noexcept -> ConstReferenceType
		{
			ORION_ASSERT_DEBUG_SLOW(_data);
			return *_data[_size - 1];
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::Data() noexcept -> PointerType
		{
			ORION_ASSERT_DEBUG_SLOW(_data);
			return const_cast<PointerType>(_data);
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::Data() const noexcept -> ConstPointerType
		{
			ORION_ASSERT_DEBUG_SLOW(_data);
			return _data;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::Find(ThisType view, SizeType start_index) const noexcept
			-> SizeType
		{
			ORION_ASSERT_DEBUG_SLOW(_data);
			ORION_ASSERT_DEBUG_SLOW(_size > 0);
			ORION_ASSERT_DEBUG_SLOW(start_index <= _size);
			ORION_ASSERT_DEBUG_SLOW(view.Data());
			ORION_ASSERT_DEBUG_SLOW(view.Size() > 0);

			CharType sequence_start_character = view.Data()[0];
			for (SizeType index = start_index; index < Size(); ++index) {
				if (_data[index] != sequence_start_character) {
					// NOTE: We didn't find the start of the sequence.
					continue;
				}

				SizeType pivot_index = index;
				if (pivot_index + view.Size() > Size()) {
					// NOTE: Sequence is only partly present or not at all - either way we didn't match it whole.
					return k_invalid_index;
				}

				Bool8 sequence_found    = true;
				SizeType sequence_index = 0;
				for (; sequence_index < view.Size(); ++sequence_index) {
					if (_data[pivot_index + sequence_index] != view.Data()[sequence_index]) {
						sequence_found = false;
						break;
					}
				}

				if (!sequence_found) {
					index += sequence_index;
					continue;
				}

				return pivot_index;
			}

			return k_invalid_index;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::Hash() const noexcept -> HashType
		{
			ORION_ASSERT_DEBUG_SLOW(_data);
			ORION_ASSERT_DEBUG_SLOW(_size > 0);
			return FNV1AHash(_data, _size);
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::IsEmpty() const noexcept -> Bool8
		{
			return _size == 0;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::Size() const noexcept -> SizeType
		{
			return _size;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::ByteSize() const noexcept -> SizeType
		{
			return _size * sizeof(ValueType);
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::operator[](SizeType index) noexcept -> ReferenceType
		{
			ORION_ASSERT_DEBUG_SLOW(index < _size);
			return const_cast<PointerType>(_data)[index];
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::operator[](SizeType index) const noexcept
			-> ConstReferenceType
		{
			ORION_ASSERT_DEBUG_SLOW(index < _size);
			return _data[index];
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::operator==(const ThisType& other) const noexcept -> Bool8
		{
			return DoCompare(other) == 0;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::operator!=(const ThisType& other) const noexcept -> Bool8
		{
			return !(*this == other);
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::operator<(const ThisType& other) const noexcept -> Bool8
		{
			return DoCompare(other) < 0;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::operator<=(const ThisType& other) const noexcept -> Bool8
		{
			return DoCompare(other) <= 0;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::operator>(const ThisType& other) const noexcept -> Bool8
		{
			return DoCompare(other) > 0;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::operator>=(const ThisType& other) const noexcept -> Bool8
		{
			return DoCompare(other) >= 0;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::begin() const noexcept -> ConstPointerType
		{
			ORION_ASSERT_DEBUG_SLOW(_size > 0);
			return _data;
		}

		template <StringEncoding T>
		ORION_FORCE_INLINE constexpr auto StringViewBase<T>::end() const noexcept -> ConstPointerType
		{
			ORION_ASSERT_DEBUG_SLOW(_size > 0);
			return _data + _size;
		}

		template <StringEncoding T>
		constexpr auto StringViewBase<T>::DoCompare(const ThisType& other) const noexcept -> Int32
		{
			if (Size() < other.Size()) {
				return true;
			}

			if (!Data()) {
				return !other.Data();
			}

			SizeType size_in_bytes = Math::Min(Size(), other.Size()) * sizeof(CharType);
			return Platform::MemoryCompare(Data(), other.Data(), size_in_bytes);
		}
	}  // namespace Internal
}  // namespace Orion::Engine
