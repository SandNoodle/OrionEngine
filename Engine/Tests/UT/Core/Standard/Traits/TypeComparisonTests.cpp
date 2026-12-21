#include "OrionEngine.h"

#include "Core/Standard/Traits/TypeComparison.h"

namespace Orion::Engine::Traits::UT
{
	struct TypeComparisonStructHelper
	{
	};

	struct TypeComparisonClassHelper
	{
	};

	enum class TypeComparisonScopedEnumHelper : UInt8
	{
	};

	enum TypeComparisonUnscopedEnumHelper : UInt8
	{
	};

	using TypeComparisonFunctionPointerHelper = void (*)();

	// --- [ TestCase: IsSame ] ---
	static_assert(IsSame<void, void>);      // Identical fundamental types.
	static_assert(!IsSame<UInt8, UInt16>);  // Different fundamental types.
	static_assert(!IsSame<UInt8, UInt8*>);  // Fundamental type and pointer to the same type.
	static_assert(!IsSame<TypeComparisonScopedEnumHelper, TypeComparisonUnscopedEnumHelper>);  // C and C++ enums.
	static_assert(IsSame<TypeComparisonStructHelper, TypeComparisonStructHelper>);  // Identical compound types (struct)
	static_assert(IsSame<TypeComparisonClassHelper, TypeComparisonClassHelper>);    // Identical compound types (class)
	static_assert(!IsSame<TypeComparisonStructHelper, TypeComparisonClassHelper>);  // Different compound types.
	static_assert(IsSame<TypeComparisonFunctionPointerHelper, void (*)()>);  // Function pointer to an identical one.
	static_assert(IsSame<TypeComparisonFunctionPointerHelper,
	                     TypeComparisonFunctionPointerHelper>);          // Identical function pointers.
	static_assert(!IsSame<void*, TypeComparisonFunctionPointerHelper>);  // Function pointer and pointer to void.
	static_assert(!IsSame<void*, decltype(nullptr)>);                    // Pointer to void* and type of the nullptr.

	// --- [ TestCase: SameAs ] ---
	static_assert(SameAs<void, void>);      // Identical fundamental types.
	static_assert(!SameAs<UInt8, UInt16>);  // Different fundamental types.
	static_assert(!SameAs<UInt8, UInt8*>);  // Fundamental type and pointer to the same type.
	static_assert(!SameAs<TypeComparisonScopedEnumHelper, TypeComparisonUnscopedEnumHelper>);  // C and C++ enums.
	static_assert(SameAs<TypeComparisonStructHelper, TypeComparisonStructHelper>);  // Identical compound types (struct)
	static_assert(SameAs<TypeComparisonClassHelper, TypeComparisonClassHelper>);    // Identical compound types (class)
	static_assert(!SameAs<TypeComparisonStructHelper, TypeComparisonClassHelper>);  // Different compound types.
	static_assert(SameAs<TypeComparisonFunctionPointerHelper, void (*)()>);  // Function pointer to an identical one.
	static_assert(SameAs<TypeComparisonFunctionPointerHelper,
	                     TypeComparisonFunctionPointerHelper>);          // Identical function pointers.
	static_assert(!SameAs<void*, TypeComparisonFunctionPointerHelper>);  // Function pointer and pointer to void.
	static_assert(!SameAs<void*, decltype(nullptr)>);                    // Pointer to void* and type of the nullptr.

}  // namespace Orion::Engine::Traits::UT
