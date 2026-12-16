#pragma once

namespace Orion::Engine
{
	namespace Internal
	{
		// clang-format off
		template <typename T> struct RemoveReference { using Type = T; };
		template <typename T> struct RemoveReference<T&> { using Type = T; };
		template <typename T> struct RemoveReference<const T&> { using Type = T; };
		// clang-format on

		// clang-format off
		template <typename T> struct RemoveConst { using Type = T; };
		template <typename T> struct RemoveConst<const T> { using Type = T; };
		// clang-format on

		// clang-format off
		template <typename T> struct RemoveVolatile { using Type = T; };
		template <typename T> struct RemoveVolatile<volatile T> { using Type = T; };
		// clang-format on

		// clang-format off
		template <typename T> struct RemoveConstVolatile { using Type = T; };
		template <typename T> struct RemoveConstVolatile<const T> { using Type = T; };
		template <typename T> struct RemoveConstVolatile<volatile T> { using Type = T; };
		template <typename T> struct RemoveConstVolatile<const volatile T> { using Type = T; };
		// clang-format on

		// clang-format off
		template <typename T> struct RemovePointer { using Type = T; };
		template <typename T> struct RemovePointer<T*> { using Type = T; };
		template <typename T> struct RemovePointer<const T*> { using Type = T; };
		template <typename T> struct RemovePointer<volatile T*> { using Type = T; };
		template <typename T> struct RemovePointer<const volatile T*> { using Type = T; };
		// clang-format on

		// clang-format off
		template <typename T> struct AddConst { using Type = const T; };
		template <typename T> struct AddVolatile { using Type = volatile T; };
		template <typename T> struct AddConstVolatile { using Type = const volatile T; };
		// clang-format on

		// clang-format off
		// NOLINTBEGIN(readability-identifier-naming)
		template <typename T> struct TypeIdentity { using Type = T; };
		template <typename T> auto TryAddLValueReference(int) -> TypeIdentity<T&>;
		template <typename T> auto TryAddLValueReference(...) -> TypeIdentity<T>;
		template <typename T> auto TryAddRValueReference(int) -> TypeIdentity<T&&>;
		template <typename T> auto TryAddRValueReference(...) -> TypeIdentity<T>;
		// NOLINTEND(readability-identifier-naming)
		template <typename T> struct AddLValueReference : decltype(TryAddLValueReference<T>(0)) {};
		template <typename T> struct AddRValueReference : decltype(TryAddRValueReference<T>(0)) {};
		// clang-format on

		// NOLINTBEGIN(readability-identifier-naming)
		// clang-format off
		template <class T> inline constexpr bool IsLValueReference     = false;
		template <class T> inline constexpr bool IsLValueReference<T&> = true;
		// clang-format on

		// clang-format off
		template <class T> inline constexpr bool IsRValueReference      = false;
		template <class T> inline constexpr bool IsRValueReference<T&&> = true;
		// clang-format on

		// clang-format off
		template <typename T> inline constexpr bool IsVolatile                    = false;
		template <typename T> inline constexpr bool IsVolatile<volatile T>        = true;
		template <typename T> inline constexpr bool IsVolatile<const volatile T>  = true;
		// clang-format on

		// clang-format off
		template <typename T> inline constexpr bool IsConst                    = false;
		template <typename T> inline constexpr bool IsConst<const T>           = true;
		template <typename T> inline constexpr bool IsConst<const volatile T>  = true;
		// clang-format on

		// clang-format off
		template <typename T> inline constexpr bool IsPointer                    = false;
		template <typename T> inline constexpr bool IsPointer<T*>                = true;
		template <typename T> inline constexpr bool IsPointer<const T*>          = true;
		template <typename T> inline constexpr bool IsPointer<volatile T*>       = true;
		template <typename T> inline constexpr bool IsPointer<const volatile T*> = true;
		// clang-format on
		// NOLINTEND(readability-identifier-naming)

		// clang-format off
		template <typename T> struct Decay : RemoveConstVolatile<T> {};
		template <typename T> struct Decay<T[]> { using Type = T*; };
		template <typename T, USize N> struct Decay<T[N]> { using Type = T*; };
		template <typename R, typename... Args> struct Decay<R(Args...)> { using Type = R (*)(Args...); };
		template <typename R, typename... Args> struct Decay<R(Args..., ...)> { using Type = R (*)(Args..., ...); };
		// clang-format on

		// clang-format off
		template <typename T>
		Bool8 IsFunctionPointerNull(const T&) { return false; }
		template <typename Result, typename... Arguments>
		Bool8 IsFunctionPointerNull(Result (*const& fn)(Arguments...)) noexcept { return fn == nullptr; }
		template <typename Result, typename Class, typename... Arguments>
		Bool8 IsFunctionPointerNull(Result (Class::* const& fn)(Arguments...)) noexcept { return fn == nullptr; }
		template <typename Result, typename Class, typename... Arguments>
		Bool8 IsFunctionPointerNull(Result (Class::* const& fn)(Arguments...) const) noexcept { return fn == nullptr; }
		// clang-format on
	}  // namespace Internal

	/// @brief Attempts to remove a reference qualifier from a given type (if present).
	template <typename T>
	using RemoveReference = Internal::RemoveReference<T>::Type;

	/// @brief Attempts to remove a const qualifier from a given type (if present).
	template <typename T>
	using RemoveConst = Internal::RemoveConst<T>::Type;

	/// @brief Attempts to remove a volatile qualifier from a given type (if present).
	template <typename T>
	using RemoveVolatile = Internal::RemoveVolatile<T>::Type;

	/// @brief Attempts to remove both const and volatile qualifiers from a type (if present).
	template <typename T>
	using RemoveConstVolatile = Internal::RemoveConstVolatile<T>::Type;

	/// @brief Attempts to remove const, volatile and reference qualifiers from a type (if present).
	template <typename T>
	using RemoveConstVolatileReference = RemoveConstVolatile<RemoveReference<T>>;

	/// @brief Attempts to remove a pointer from a type (if present).
	template <typename T>
	using RemovePointer = Internal::RemovePointer<T>::Type;

	/// @brief Attempts to add const qualifier to a type (if possible).
	template <typename T>
	using AddConst = Internal::AddConst<T>::Type;

	/// @brief Attempts to add volatile qualifier to a type (if possible).
	template <typename T>
	using AddVolatile = Internal::AddVolatile<T>::Type;

	/// @brief Attempts to add both const and volatile qualifiers to a type (if possible).
	template <typename T>
	using AddConstVolatile = Internal::AddConstVolatile<T>::Type;

	/// @brief Attempts to convert type to a L-Value reference (if possible).
	template <typename T>
	using AddLValueReference = Internal::AddLValueReference<T>::Type;

	/// @brief Attempts to convert type to a R-Value reference (if possible).
	template <typename T>
	using AddRValueReference = Internal::AddRValueReference<T>::Type;

	// NOLINTBEGIN(readability-identifier-naming)
	/// @brief Checks if a given type is an L-Value reference, evaluating to `true` if it is.
	template <class T>
	inline constexpr bool IsLValueReference = Internal::IsLValueReference<T>;

	/// @brief Checks if a given type is an R-Value reference, evaluating to `true` if it is.
	template <class T>
	inline constexpr bool IsRValueReference = Internal::IsRValueReference<T>;

	/// @brief Checks if a given type is a volatile or const volatile type, evaluating to `true` if it is.
	template <class T>
	inline constexpr bool IsVolatile = Internal::IsVolatile<T>;

	/// @brief Checks if a given type is a const or const volatile type, evaluating to `true` if it is.
	template <class T>
	inline constexpr bool IsConst = Internal::IsConst<T>;

	/// @brief Checks if a given type is a pointer type, evaluating to `true` if it is.
	template <typename T>
	inline constexpr bool IsPointer = Internal::IsPointer<T>;

	// @brief Checks if a given type is a function pointer AND is not null, evaluating to `true` if it is.
	template <typename T>
	inline constexpr bool IsFunctionPointerNull = Internal::IsFunctionPointerNull<T>;
	// NOLINTEND(readability-identifier-naming)

	/// @brief Attempts to perform type conversions to the ones performed when passing function arguments by value.
	template <typename T>
	using Decay = Internal::Decay<T>::Type;
}  // namespace Orion::Engine
