#pragma once

#include "OrionEngine.h"

#include "Platform/Compiler.h"

namespace Orion::Engine::Math
{
	/// @brief Counts the amount of 1-bits in the \p value.
	/// @param[IN, REQUIRED] value Value for which 1s will be counted.
	template <typename T>
	[[nodiscard]] ORION_FORCE_INLINE constexpr T PopCount(T value) noexcept
	{
		Int32 result = Platform::Compiler::Math::PopCount<T>(value);
		return static_cast<T>(result);
	}

	/// @brief Counts the amount of consecutive 1-bits from the most significant side ("left").
	/// @param[IN, REQUIRED] value Value for which consecutive 1s will be counted.
	template <typename T>
	[[nodiscard]] ORION_FORCE_INLINE constexpr T CountLeadingOnes(T value) noexcept
	{
		Int32 result
		    = Platform::Compiler::Math::CountLeadingOnes<T>(value, static_cast<Int32>(NumericLimits<T>::Min()));
		return static_cast<T>(result);
	}

	/// @brief Counts the amount of consecutive 1-bits from the least significant side ("right").
	/// @param[IN, REQUIRED] value Value for which consecutive 1s will be counted.
	template <typename T>
	[[nodiscard]] ORION_FORCE_INLINE constexpr T CountTrailingOnes(T value) noexcept
	{
		Int32 result
		    = Platform::Compiler::Math::CountTrailingOnes<T>(value, static_cast<Int32>(NumericLimits<T>::Min()));
		return static_cast<T>(result);
	}

	/// @brief Counts the amount of consecutive 0-bits from the most significant side ("left").
	/// @param[IN, REQUIRED] value Value for which consecutive 0s will be counted.
	template <typename T>
	[[nodiscard]] ORION_FORCE_INLINE constexpr T CountLeadingZeroes(T value) noexcept
	{
		Int32 result
		    = Platform::Compiler::Math::CountLeadingZeroes<T>(value, static_cast<Int32>(NumericLimits<T>::Min()));
		return static_cast<T>(result);
	}

	/// @brief Counts the amount of consecutive 0-bits from the least significant side ("right").
	/// @param[IN, REQUIRED] value Value for which consecutive 0s will be counted.
	template <typename T>
	[[nodiscard]] ORION_FORCE_INLINE constexpr T CountTrailingZeroes(T value) noexcept
	{
		Int32 result
		    = Platform::Compiler::Math::CountTrailingZeroes<T>(value, static_cast<Int32>(NumericLimits<T>::Min()));
		return static_cast<T>(result);
	}
}  // namespace Orion::Engine::Math
