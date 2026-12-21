#pragma once

namespace Orion::Engine::Traits
{
	namespace Internal
	{
		// clang-format off
		template <typename T> struct TypeIdentity { using Type = T; };
		template <class...> using VoidType = void;
		// clang-format on

		// clang-format off
		template <typename T> struct RemoveReference { using Type = T; };
		template <typename T> struct RemoveReference<T&> { using Type = T; };
		template <typename T> struct RemoveReference<T&&> { using Type = T; };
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
		template <typename T> auto TryAddPointer(int) -> TypeIdentity<typename RemoveReference<T>::Type*>;
		template <typename T> auto TryAddPointer(...) -> TypeIdentity<T>;
		template <typename T> struct AddPointer : decltype(TryAddPointer<T>(0)) {};
		// clang-format on

		// clang-format off
		template <typename T> struct AddConst { using Type = const T; };
		template <typename T> struct AddVolatile { using Type = volatile T; };
		template <typename T> struct AddConstVolatile { using Type = const volatile T; };
		// clang-format on

		// clang-format off
		// NOLINTBEGIN(readability-identifier-naming)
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

		// clang-format off
		template <typename T> inline constexpr bool IsUnboundedArray                = false;
		template <typename T> inline constexpr bool IsUnboundedArray<T[]>           = true;
		// clang-format on

		// clang-format off
		template <typename T> inline constexpr bool IsBoundedArray                = false;
		template <typename T, USize N> inline constexpr bool IsBoundedArray<T[N]> = true;
		// clang-format on
		// NOLINTEND(readability-identifier-naming)

		/// @brief Evaluate (at the call site) if a given type is complete, i.e. well-formed.
		/// @return Returns true if a given type T is well-formed, false otherwise.
		/// @see: https://stackoverflow.com/a/74039411
		template <typename T, typename _ = decltype([]() {})>
		consteval bool IsComplete()
		{
			return requires { typename VoidType<decltype(sizeof(T))>; };
		}

		// clang-format off
		template <bool, class T, class> struct Condition { using Type = T; };
		template <class T, class F> struct Condition<false, T, F> { using Type = F; };
		// clang-format on

		// clang-format off
		template <typename T> struct DecaySelector : Condition<IsConst<const T>, RemoveConstVolatile<T>, AddPointer<T>>::Type { };
		template <typename T> struct DecaySelector<T[]> { using Type = T*; };
		template <typename T, USize N> struct DecaySelector<T[N]> { using Type = T*; };
		template <typename T> struct Decay { using Type = DecaySelector<T>::Type; };
		template <typename T> struct Decay<T&> { using Type = DecaySelector<T>::Type; };
		template <typename T> struct Decay<T&&> { using Type = DecaySelector<T>::Type; };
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

	/// @brief Attempts to add a pointer to a type (if possible).
	template <typename T>
	using AddPointer = Internal::AddPointer<T>::Type;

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

	/// @brief Checks if a given type is an unbounded array type, evaluating to `true` if it is.
	template <typename T>
	inline constexpr bool IsUnboundedArray = Internal::IsUnboundedArray<T>;

	/// @brief Checks if a given type is a bounded array type, evaluating to `true` if it is.
	template <typename T>
	inline constexpr bool IsBoundedArray = Internal::IsBoundedArray<T>;
	// NOLINTEND(readability-identifier-naming)

	/// @brief Attempts to perform type conversions to the ones performed when passing function arguments by value.
	template <typename T>
	using Decay = Internal::Decay<T>::Type;
}  // namespace Orion::Engine::Traits
