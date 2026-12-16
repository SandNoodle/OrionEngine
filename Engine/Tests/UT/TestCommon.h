#pragma once

#include <gtest/gtest.h>

#include "OrionEngine.h"

#include "Core/Standard/Algorithms/Hash.h"
#include "Core/Standard/Containers/String.h"
#include "Core/Standard/Containers/StringView.h"

#include <ostream>

namespace Orion::Engine::UT
{
	using PrimitiveTypes = ::testing::Types<Bool8,
	                                        Bool16,
	                                        Bool32,
	                                        Bool64,
	                                        UInt8,
	                                        UInt16,
	                                        UInt32,
	                                        UInt64,
	                                        Int8,
	                                        Int16,
	                                        Int32,
	                                        Int64,
	                                        Char8,
	                                        Char16,
	                                        Char32,
	                                        Float32,
	                                        Float64,
	                                        USize,
	                                        ISize>;

	struct ComplexType
	{
		public:
		using ValueType = Int32;

		public:
		ValueType x{ 0 };

		public:
		constexpr ComplexType();
		constexpr explicit ComplexType(ValueType x);
		constexpr ComplexType(const ComplexType& other) noexcept;
		constexpr ComplexType(ComplexType&& other) noexcept;
		constexpr ComplexType& operator=(const ComplexType& other) noexcept;
		constexpr ComplexType& operator=(ComplexType&& other) noexcept;
		constexpr ~ComplexType() noexcept;

#define ORION_COMPLEX_TYPE_ARITHMETIC_OPERATOR_LIST \
	ORION_OPERATOR(+=)                              \
	ORION_OPERATOR(-=)                              \
	ORION_OPERATOR(*=)                              \
	ORION_OPERATOR(/=)

#define ORION_OPERATOR(op)                                            \
	constexpr ComplexType& operator op(const ComplexType& c) noexcept \
	{                                                                 \
		x op c.x;                                                     \
		return *this;                                                 \
	}
		ORION_COMPLEX_TYPE_ARITHMETIC_OPERATOR_LIST
#undef ORION_OPERATOR
#undef ORION_COMPLEX_TYPE_ARITHMETIC_OPERATOR_LIST
	};  // namespace Orion::Engine::UT
	static_assert(!Traits::IsTriviallyConstructible<ComplexType>, "ComplexType cannot be trivially constructible.");
	static_assert(!Traits::IsTriviallyCopyable<ComplexType>, "ComplexType cannot be trivially copyable.");
	static_assert(!Traits::IsTriviallyDestructible<ComplexType>, "ComplexType cannot be trivially destructible.");

	constexpr ComplexType::ComplexType() {}
	constexpr ComplexType::ComplexType(const ValueType x) : x(x) {}
	constexpr ComplexType::ComplexType(const ComplexType& other) noexcept : x(other.x) {}
	constexpr ComplexType::ComplexType(ComplexType&& other) noexcept : x(other.x) {}
	constexpr ComplexType::~ComplexType() noexcept {}
	constexpr ComplexType& ComplexType::operator=(const ComplexType& other) noexcept
	{
		if (this != &other) {
			x = other.x;
		}
		return *this;
	}
	constexpr ComplexType& ComplexType::operator=(ComplexType&& other) noexcept
	{
		if (this != &other) {
			Swap(x, other.x);
		}
		return *this;
	}

#define ORION_COMPLEX_TYPE_COMPARISON_OPERATOR_LIST \
	ORION_OPERATOR(==)                              \
	ORION_OPERATOR(!=)                              \
	ORION_OPERATOR(<)                               \
	ORION_OPERATOR(<=)                              \
	ORION_OPERATOR(>)                               \
	ORION_OPERATOR(>=)

#define ORION_OPERATOR(op)                                                                            \
	[[nodiscard]] constexpr bool operator op(const ComplexType& lhs, const ComplexType& rhs) noexcept \
	{                                                                                                 \
		return lhs.x op rhs.x;                                                                        \
	}
	ORION_COMPLEX_TYPE_COMPARISON_OPERATOR_LIST
#undef ORION_OPERATOR
#undef ORION_COMPLEX_TYPE_COMPARISON_OPERATOR_LIST

#define ORION_COMPLEX_TYPE_ARITHMETIC_OPERATOR_LIST \
	ORION_OPERATOR(+)                               \
	ORION_OPERATOR(-)                               \
	ORION_OPERATOR(*)                               \
	ORION_OPERATOR(/)

#define ORION_OPERATOR(op)                                                                                   \
	[[nodiscard]] constexpr ComplexType operator op(const ComplexType& lhs, const ComplexType& rhs) noexcept \
	{                                                                                                        \
		return ComplexType(lhs.x op rhs.x);                                                                  \
	}
	ORION_COMPLEX_TYPE_ARITHMETIC_OPERATOR_LIST
#undef ORION_OPERATOR
#undef ORION_COMPLEX_TYPE_ARITHMETIC_OPERATOR_LIST

	inline std::ostream& operator<<(std::ostream& os, const ComplexType& c)
	{
		return os << '[' << c.x << ']';
	}
}  // namespace Orion::Engine::UT

namespace Orion::Engine
{
	inline std::ostream& operator<<(std::ostream& os, const StringView& c)
	{
		os << '[';
		for (StringView::SizeType index = 0; index < c.Size(); ++index) {
			os << static_cast<char>(c[index]);
		}
		os << ']';
		return os;
	}

	inline std::ostream& operator<<(std::ostream& os, const String& c)
	{
		os << '[';
		for (StringView::SizeType index = 0; index < c.Size(); ++index) {
			os << static_cast<char>(c[index]);
		}
		os << ']';
		return os;
	}
}  // namespace Orion::Engine

template <>
struct Orion::Engine::Algorithm::Hash<Orion::Engine::UT::ComplexType>
{
	public:
	using ValueType = UT::ComplexType;
	using SizeType  = USize;

	public:
	ORION_FORCE_INLINE constexpr SizeType operator()(const ValueType& v) const noexcept
	{
		return static_cast<SizeType>(v.x);
	}
};  // namespace Orion::Engine
