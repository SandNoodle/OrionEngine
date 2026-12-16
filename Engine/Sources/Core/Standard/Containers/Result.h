#pragma once

#include "OrionEngine.h"

#include "Core/Assert.h"
#include "Core/Standard/Containers/String.h"
#include "Core/Standard/Containers/StringView.h"
#include "Core/Standard/Memory/Lifetime.h"
#include "Core/Standard/Traits/TypeProperties.h"
#include "Core/Standard/Utility/MoveAndForward.h"

namespace Orion::Engine
{
	namespace Internal
	{
		/// @brief Concept that defines types supported by the Result type.
		template <typename T, typename E>
		concept ResultKind = !Traits::IsLValueReference<T> && !Traits::IsLValueReference<E> && !Traits::IsSame<T, E>;
	}  // namespace Internal

	/// @brief Represents generic Error type.
	class Error final
	{
		private:
		String _message{};

		public:
		constexpr explicit Error() noexcept;
		constexpr explicit Error(const String& message) noexcept;
		constexpr explicit Error(String&& message) noexcept;

		[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator==(const Error& other) const noexcept;
		[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 operator!=(const Error& other) const noexcept;

		[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 HasMessage() const noexcept;
		[[nodiscard]] ORION_FORCE_INLINE constexpr StringView Message() const noexcept;
	};

	/// @brief Represents a type-safe union of two types; a value type and an error type.
	/// In reality, it's just a thin wrapper around C-styled union, with additional member for differentiation which
	/// value type is present.
	/// @tparam T Expected type to be stored.
	/// @tparam E Error type to be stored, if expected type is not present.
	template <typename T, typename E = Error>
		requires(Internal::ResultKind<T, E>)
	class [[nodiscard]] Result final
	{
		public:
		using ValueType = T;
		using ErrorType = E;

		private:
		union
		{
			ValueType _value;
			ErrorType _error;
		};
		Bool8 _has_value;

		public:
		constexpr Result() noexcept;
		constexpr Result(const ValueType&) noexcept;
		constexpr Result(ValueType&&) noexcept;
		constexpr Result(const ErrorType&) noexcept;
		constexpr Result(ErrorType&&) noexcept;
		constexpr Result(const Result&) noexcept;
		constexpr Result(Result&&) noexcept;
		constexpr ~Result() noexcept;

		constexpr Result& operator=(ValueType&&) noexcept;
		constexpr Result& operator=(const ValueType&) noexcept;
		constexpr Result& operator=(ErrorType&&) noexcept;
		constexpr Result& operator=(const ErrorType&) noexcept;
		constexpr Result& operator=(const Result&) noexcept;
		constexpr Result& operator=(Result&&) noexcept;
		ORION_FORCE_INLINE constexpr ValueType& operator*() & noexcept;
		ORION_FORCE_INLINE constexpr const ValueType& operator*() const& noexcept;
		ORION_FORCE_INLINE constexpr ValueType&& operator*() && noexcept;
		ORION_FORCE_INLINE constexpr const ValueType&& operator*() const&& noexcept;
		ORION_FORCE_INLINE constexpr ValueType* operator->() noexcept;
		ORION_FORCE_INLINE constexpr const ValueType* operator->() const noexcept;

		/// @brief Checks if Result contains a value type at this given moment.
		[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 IsValue() const noexcept;

		/// @brief Checks if Result contains an error type at this given moment.
		[[nodiscard]] ORION_FORCE_INLINE constexpr Bool8 IsError() const noexcept;

		/// @brief Returns value contained by this Result.
		/// @warning Assumes that IsValue() has returned true - otherwise the behavior is not defined.
		/// @{
		[[nodiscard]] ORION_FORCE_INLINE constexpr const ValueType& Value() const noexcept;
		[[nodiscard]] ORION_FORCE_INLINE constexpr ValueType& Value() noexcept;
		/// @}

		/// @brief Returns value contained by this Result if it is present, or \p value otherwise.
		/// @{
		[[nodiscard]] ORION_FORCE_INLINE constexpr ValueType ValueOr(const ValueType& value) noexcept;
		[[nodiscard]] ORION_FORCE_INLINE constexpr ValueType ValueOr(ValueType&& value) noexcept;
		[[nodiscard]] ORION_FORCE_INLINE constexpr ValueType ValueOr(const ValueType& value) const noexcept;
		[[nodiscard]] ORION_FORCE_INLINE constexpr ValueType ValueOr(ValueType&& value) const noexcept;
		/// @}

		/// @brief Returns value contained by this Result if it is present, or default value for type otherwise.
		/// @{
		[[nodiscard]] ORION_FORCE_INLINE constexpr ValueType ValueOrDefault() noexcept;
		[[nodiscard]] ORION_FORCE_INLINE constexpr ValueType ValueOrDefault() const noexcept;
		/// @}

		/// @brief Returns error value contained by this Result.
		/// @warning Assumes that IsError() has returned true - otherwise the behavior is not defined.
		/// @{
		[[nodiscard]] ORION_FORCE_INLINE constexpr const ErrorType& Error() const noexcept;
		[[nodiscard]] ORION_FORCE_INLINE constexpr ErrorType& Error() noexcept;
		/// @}
	};

	// -- Implementation.
	constexpr Error::Error() noexcept : _message() {}

	constexpr Error::Error(const String& message) noexcept : _message(message) {}

	constexpr Error::Error(String&& message) noexcept : _message(Move(message)) {}

	ORION_FORCE_INLINE constexpr auto Error::operator==(const Error& other) const noexcept -> Bool8
	{
		return _message == other._message;
	}
	ORION_FORCE_INLINE constexpr auto Error::operator!=(const Error& other) const noexcept -> Bool8
	{
		return !(*this == other);
	}

	ORION_FORCE_INLINE constexpr auto Error::HasMessage() const noexcept -> Bool8
	{
		return _message.IsEmpty();
	}
	ORION_FORCE_INLINE constexpr auto Error::Message() const noexcept -> StringView
	{
		return StringView(_message.Data(), _message.Size());
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr Result<T, E>::Result() noexcept : _value(ValueType()), _has_value(true)
	{
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr Result<T, E>::Result(const ValueType& value) noexcept : _value(value), _has_value(true)
	{
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr Result<T, E>::Result(ValueType&& value) noexcept : _value(Move(value)), _has_value(true)
	{
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr Result<T, E>::Result(const ErrorType& error) noexcept : _error(error), _has_value(false)
	{
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr Result<T, E>::Result(ErrorType&& error) noexcept : _error(Move(error)), _has_value(false)
	{
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr Result<T, E>::Result(const Result& other) noexcept : _has_value(other._has_value)
	{
		if (_has_value) {
			Memory::ConstructItem(&_value, other._value);
		} else {
			Memory::ConstructItem(&_error, other._error);
		}
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr Result<T, E>::Result(Result&& other) noexcept : _has_value(other._has_value)
	{
		if (_has_value) {
			Memory::ConstructItem(&_value, Move(other._value));
		} else {
			Memory::ConstructItem(&_error, Move(other._error));
		}
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr Result<T, E>::~Result() noexcept
	{
		if (_has_value) {
			Memory::DestructItems(&_value, 1);
		} else {
			Memory::DestructItems(&_error, 1);
		}
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr auto Result<T, E>::operator=(ValueType&& value) noexcept -> Result&
	{
		if (_has_value) {
			Memory::DestructItems(&_value, 1);
		} else {
			Memory::DestructItems(&_error, 1);
		}
		Memory::ConstructItem(&_value, Move(value));
		_has_value = true;
		return *this;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr auto Result<T, E>::operator=(const ValueType& value) noexcept -> Result&
	{
		if (_has_value) {
			Memory::DestructItems(&_value, 1);
		} else {
			Memory::DestructItems(&_error, 1);
		}
		Memory::ConstructItem(&_value, value);
		_has_value = true;
		return *this;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr auto Result<T, E>::operator=(ErrorType&& error) noexcept -> Result&
	{
		if (_has_value) {
			Memory::DestructItems(&_value, 1);
		} else {
			Memory::DestructItems(&_error, 1);
		}
		Memory::ConstructItem(&_error, Move(error));
		_has_value = false;
		return *this;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr auto Result<T, E>::operator=(const ErrorType& error) noexcept -> Result&
	{
		if (_has_value) {
			Memory::DestructItems(&_value, 1);
		} else {
			Memory::DestructItems(&_error, 1);
		}
		Memory::ConstructItem(&_error, error);
		_has_value = false;
		return *this;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr auto Result<T, E>::operator=(const Result& other) noexcept -> Result&
	{
		if (this != &other) {
			if (_has_value) {
				Memory::DestructItems(&_value, 1);
			} else {
				Memory::DestructItems(&_error, 1);
			}
			_has_value = other._has_value;
			if (_has_value) {
				Memory::ConstructItem(&_value, other._value);
			} else {
				Memory::ConstructItem(&_error, other._error);
			}
		}
		return *this;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr auto Result<T, E>::operator=(Result&& other) noexcept -> Result&
	{
		if (this != &other) {
			if (_has_value) {
				Memory::DestructItems(&_value, 1);
			} else {
				Memory::DestructItems(&_error, 1);
			}
			_has_value = other._has_value;
			if (_has_value) {
				Memory::ConstructItem(&_value, Move(other._value));
			} else {
				Memory::ConstructItem(&_error, Move(other._error));
			}
		}
		return *this;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	ORION_FORCE_INLINE constexpr auto Result<T, E>::operator*() & noexcept -> ValueType&
	{
		ORION_ASSERT_DEBUG_SLOW(_has_value);
		return _value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	ORION_FORCE_INLINE constexpr auto Result<T, E>::operator*() const& noexcept -> const ValueType&
	{
		ORION_ASSERT_DEBUG_SLOW(_has_value);
		return _value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	ORION_FORCE_INLINE constexpr auto Result<T, E>::operator*() && noexcept -> ValueType&&
	{
		ORION_ASSERT_DEBUG_SLOW(_has_value);
		return _value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	ORION_FORCE_INLINE constexpr auto Result<T, E>::operator*() const&& noexcept -> const ValueType&&
	{
		ORION_ASSERT_DEBUG_SLOW(_has_value);
		return _value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	ORION_FORCE_INLINE constexpr auto Result<T, E>::operator->() noexcept -> ValueType*
	{
		ORION_ASSERT_DEBUG_SLOW(_has_value);
		return &_value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	ORION_FORCE_INLINE constexpr auto Result<T, E>::operator->() const noexcept -> const ValueType*
	{
		ORION_ASSERT_DEBUG_SLOW(_has_value);
		return &_value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr auto Result<T, E>::IsValue() const noexcept -> Bool8
	{
		return _has_value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	constexpr auto Result<T, E>::IsError() const noexcept -> Bool8
	{
		return !_has_value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	[[nodiscard]] ORION_FORCE_INLINE constexpr auto Result<T, E>::Value() const noexcept -> const ValueType&
	{
		ORION_ASSERT_DEBUG_SLOW(_has_value);
		return _value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	[[nodiscard]] ORION_FORCE_INLINE constexpr auto Result<T, E>::Value() noexcept -> ValueType&
	{
		ORION_ASSERT_DEBUG_SLOW(_has_value);
		return _value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	[[nodiscard]] ORION_FORCE_INLINE constexpr auto Result<T, E>::ValueOr(const ValueType& value) noexcept -> ValueType
	{
		return _has_value ? _value : value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	[[nodiscard]] ORION_FORCE_INLINE constexpr auto Result<T, E>::ValueOr(ValueType&& value) noexcept -> ValueType
	{
		return _has_value ? _value : value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	[[nodiscard]] ORION_FORCE_INLINE constexpr auto Result<T, E>::ValueOr(const ValueType& value) const noexcept
		-> ValueType
	{
		return _has_value ? _value : value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	[[nodiscard]] ORION_FORCE_INLINE constexpr auto Result<T, E>::ValueOr(ValueType&& value) const noexcept -> ValueType
	{
		return _has_value ? _value : value;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	[[nodiscard]] ORION_FORCE_INLINE constexpr auto Result<T, E>::ValueOrDefault() noexcept -> ValueType
	{
		return _has_value ? _value : ValueType();
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	[[nodiscard]] ORION_FORCE_INLINE constexpr auto Result<T, E>::ValueOrDefault() const noexcept -> ValueType
	{
		return _has_value ? _value : ValueType();
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	[[nodiscard]] ORION_FORCE_INLINE constexpr auto Result<T, E>::Error() const noexcept -> const ErrorType&
	{
		ORION_ASSERT_DEBUG_SLOW(!_has_value);
		return _error;
	}

	template <typename T, typename E>
		requires(Internal::ResultKind<T, E>)
	[[nodiscard]] ORION_FORCE_INLINE constexpr auto Result<T, E>::Error() noexcept -> ErrorType&
	{
		ORION_ASSERT_DEBUG_SLOW(!_has_value);
		return _error;
	}
}  // namespace Orion::Engine
