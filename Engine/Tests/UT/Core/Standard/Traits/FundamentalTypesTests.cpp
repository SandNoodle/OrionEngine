#include "OrionEngine.h"

#include "Core/Standard/Traits/FundamentalTypes.h"

#include "Core/Standard/Traits/TypeComparison.h"

namespace Orion::Engine::Traits::UT
{
	/// @brief Tests if a given \p Concept is satisfied by a fundamental (possibly CV-qualified) \p Type.
#define ORION_TEST_FUNDAMENTAL_TYPE(Concept, Type) \
	static_assert(Concept<Type>);                  \
	static_assert(Concept<const Type>);            \
	static_assert(Concept<volatile Type>);         \
	static_assert(Concept<const volatile Type>);   \
	static_assert(!Concept<Type*>);                \
	static_assert(!Concept<const Type*>);          \
	static_assert(!Concept<volatile Type*>);       \
	static_assert(!Concept<const volatile Type*>);

	struct FundamentalTypesStructHelper
	{
	};

	class FundamentalTypesClassHelper
	{
	};

	enum class FundamentalTypesScopedEnumHelper : UInt8
	{
		A = 0,
		B = 1,
		C = 2,
	};

	enum FundamentalTypesUnscopedEnumHelper : UInt8
	{
		// NOLINTBEGIN(readability-identifier-naming)
		FundamentalTypesUnscopedEnumHelper_A = 3,
		FundamentalTypesUnscopedEnumHelper_B = 4,
		FundamentalTypesUnscopedEnumHelper_C = 5,
		// NOLINTEND(readability-identifier-naming)
	};

	static void HelperFunction() noexcept {}

	// --- [ TestCase: EnumKind ] ---
	static_assert(EnumKind<FundamentalTypesScopedEnumHelper>);
	static_assert(EnumKind<FundamentalTypesUnscopedEnumHelper>);
	static_assert(!EnumKind<FundamentalTypesStructHelper>);
	static_assert(!EnumKind<FundamentalTypesClassHelper>);
	static_assert(!EnumKind<decltype(HelperFunction)>);
	static_assert(!EnumKind<UInt8>);

	// --- [ TestCase: ScopedEnumKind ] ---
	static_assert(ScopedEnumKind<FundamentalTypesScopedEnumHelper>);
	static_assert(!ScopedEnumKind<FundamentalTypesUnscopedEnumHelper>,
	              "Expected UnscopedEnumHelper NOT To satisfy ScopedEnumKind concept.");
	static_assert(!ScopedEnumKind<FundamentalTypesStructHelper>);
	static_assert(!ScopedEnumKind<FundamentalTypesClassHelper>);
	static_assert(!ScopedEnumKind<decltype(HelperFunction)>,
	              "Expected HelperFunction NOT to satisfy ScopedEnumKind concept.");
	static_assert(!ScopedEnumKind<UInt8>);

	// --- [ TestCase: EnumUnderlyingType ] ---
	static_assert(SameAs<EnumUnderlyingType<FundamentalTypesScopedEnumHelper>, UInt8>,
	              "Expected ScopedEnumHelper to be of UInt8 underlying type.");
	static_assert(!SameAs<EnumUnderlyingType<FundamentalTypesScopedEnumHelper>, Float32>,
	              "Expected ScopedEnumHelper to be of UInt8 underlying type.");
	static_assert(SameAs<EnumUnderlyingType<FundamentalTypesUnscopedEnumHelper>, UInt8>,
	              "Expected ScopedEnumHelper to be of UInt8 underlying type.");
	static_assert(!SameAs<EnumUnderlyingType<FundamentalTypesUnscopedEnumHelper>, Float32>,
	              "Expected ScopedEnumHelper to be of UInt8 underlying type.");

	// --- [ TestCase: EnumAsUnderlyingType ] ---
	static_assert(EnumAsUnderlyingType(FundamentalTypesScopedEnumHelper::A) == 0,
	              "Expected ScopedEnumHelper::B to decay into a value of 0.");
	static_assert(EnumAsUnderlyingType(FundamentalTypesScopedEnumHelper::B) == 1,
	              "Expected ScopedEnumHelper::B to decay into a value of 1.");
	static_assert(EnumAsUnderlyingType(FundamentalTypesScopedEnumHelper::C) == 2,
	              "Expected ScopedEnumHelper::B to decay into a value of 2.");
	static_assert(EnumAsUnderlyingType(FundamentalTypesUnscopedEnumHelper_A) == 3,
	              "Expected ScopedEnumHelper::B to decay into a value of 3.");
	static_assert(EnumAsUnderlyingType(FundamentalTypesUnscopedEnumHelper_B) == 4,
	              "Expected ScopedEnumHelper::B to decay into a value of 4.");
	static_assert(EnumAsUnderlyingType(FundamentalTypesUnscopedEnumHelper_C) == 5,
	              "Expected ScopedEnumHelper::B to decay into a value of 5.");

	// --- [ TestCase: VoidKind ] ---
	ORION_TEST_FUNDAMENTAL_TYPE(VoidKind, void);

	static_assert(!VoidKind<FundamentalTypesScopedEnumHelper>);
	static_assert(!VoidKind<FundamentalTypesUnscopedEnumHelper>);
	static_assert(!VoidKind<FundamentalTypesStructHelper>);
	static_assert(!VoidKind<FundamentalTypesClassHelper>);
	static_assert(!VoidKind<decltype(HelperFunction)>);
	static_assert(!VoidKind<UInt8>, "Expected other primitive types NOT to satisfy VoidKind concept.");

	// --- [ TestCase: ByteKind ] ---
	ORION_TEST_FUNDAMENTAL_TYPE(ByteKind, Byte);

	static_assert(!ByteKind<FundamentalTypesScopedEnumHelper>);
	static_assert(!ByteKind<FundamentalTypesUnscopedEnumHelper>);
	static_assert(!ByteKind<FundamentalTypesStructHelper>);
	static_assert(!ByteKind<FundamentalTypesClassHelper>);
	static_assert(!ByteKind<decltype(HelperFunction)>);
	static_assert(!ByteKind<UInt16>, "Expected other primitive types NOT to satisfy ByteKind concept.");

	// --- [ TestCase: BooleanKind ] ---
	ORION_TEST_FUNDAMENTAL_TYPE(BooleanKind, Bool8);
	ORION_TEST_FUNDAMENTAL_TYPE(BooleanKind, Bool16);
	ORION_TEST_FUNDAMENTAL_TYPE(BooleanKind, Bool32);
	ORION_TEST_FUNDAMENTAL_TYPE(BooleanKind, Bool64);

	static_assert(!BooleanKind<FundamentalTypesScopedEnumHelper>);
	static_assert(!BooleanKind<FundamentalTypesUnscopedEnumHelper>);
	static_assert(!BooleanKind<FundamentalTypesStructHelper>);
	static_assert(!BooleanKind<FundamentalTypesClassHelper>);
	static_assert(!BooleanKind<decltype(HelperFunction)>);
	static_assert(!BooleanKind<Int8>, "Expected other primitive types NOT to satisfy BooleanKind concept.");

	// --- [ TestCase: CharacterKind ] ---
	ORION_TEST_FUNDAMENTAL_TYPE(CharacterKind, Char8);
	ORION_TEST_FUNDAMENTAL_TYPE(CharacterKind, Char16);
	ORION_TEST_FUNDAMENTAL_TYPE(CharacterKind, Char32);

	static_assert(!CharacterKind<FundamentalTypesScopedEnumHelper>);
	static_assert(!CharacterKind<FundamentalTypesUnscopedEnumHelper>);
	static_assert(!CharacterKind<FundamentalTypesStructHelper>);
	static_assert(!CharacterKind<FundamentalTypesClassHelper>);
	static_assert(!CharacterKind<decltype(HelperFunction)>);
	static_assert(!CharacterKind<Int8>, "Expected other primitive types NOT to satisfy CharacterKind concept.");

	// --- [ TestCase: FloatingPointKind ] ---
	ORION_TEST_FUNDAMENTAL_TYPE(FloatingPointKind, Float32);
	ORION_TEST_FUNDAMENTAL_TYPE(FloatingPointKind, Float64);

	static_assert(!FloatingPointKind<FundamentalTypesScopedEnumHelper>);
	static_assert(!FloatingPointKind<FundamentalTypesUnscopedEnumHelper>);
	static_assert(!FloatingPointKind<FundamentalTypesStructHelper>);
	static_assert(!FloatingPointKind<FundamentalTypesClassHelper>);
	static_assert(!FloatingPointKind<decltype(HelperFunction)>);
	static_assert(!FloatingPointKind<Int8>, "Expected other primitive types NOT to satisfy FloatingPointKind concept.");

	// --- [ TestCase: SignedIntegerKind ] ---
	ORION_TEST_FUNDAMENTAL_TYPE(SignedIntegerKind, Int8);
	ORION_TEST_FUNDAMENTAL_TYPE(SignedIntegerKind, Int16);
	ORION_TEST_FUNDAMENTAL_TYPE(SignedIntegerKind, Int32);
	ORION_TEST_FUNDAMENTAL_TYPE(SignedIntegerKind, Int64);

	static_assert(!SignedIntegerKind<FundamentalTypesScopedEnumHelper>);
	static_assert(!SignedIntegerKind<FundamentalTypesUnscopedEnumHelper>);
	static_assert(!SignedIntegerKind<FundamentalTypesStructHelper>);
	static_assert(!SignedIntegerKind<FundamentalTypesClassHelper>);
	static_assert(!SignedIntegerKind<decltype(HelperFunction)>);
	static_assert(!SignedIntegerKind<UInt8>,
	              "Expected other primitive types NOT to satisfy SignedIntegerKind concept.");

	// --- [ TestCase: UnsignedIntegerKind ] ---
	ORION_TEST_FUNDAMENTAL_TYPE(UnsignedIntegerKind, UInt8);
	ORION_TEST_FUNDAMENTAL_TYPE(UnsignedIntegerKind, UInt16);
	ORION_TEST_FUNDAMENTAL_TYPE(UnsignedIntegerKind, UInt32);
	ORION_TEST_FUNDAMENTAL_TYPE(UnsignedIntegerKind, UInt64);

	static_assert(!UnsignedIntegerKind<FundamentalTypesScopedEnumHelper>);
	static_assert(!UnsignedIntegerKind<FundamentalTypesUnscopedEnumHelper>);
	static_assert(!UnsignedIntegerKind<FundamentalTypesStructHelper>);
	static_assert(!UnsignedIntegerKind<FundamentalTypesClassHelper>);
	static_assert(!UnsignedIntegerKind<decltype(HelperFunction)>);
	static_assert(!UnsignedIntegerKind<Int8>,
	              "Expected other primitive types NOT to satisfy UnsignedIntegerKind concept.");

	// --- [ TestCase: IntegerKind ] ---
	ORION_TEST_FUNDAMENTAL_TYPE(IntegerKind, Int8);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegerKind, Int16);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegerKind, Int32);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegerKind, Int64);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegerKind, UInt8);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegerKind, UInt16);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegerKind, UInt32);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegerKind, UInt64);

	static_assert(!IntegerKind<FundamentalTypesScopedEnumHelper>);
	static_assert(!IntegerKind<FundamentalTypesUnscopedEnumHelper>);
	static_assert(!IntegerKind<FundamentalTypesStructHelper>);
	static_assert(!IntegerKind<FundamentalTypesClassHelper>);
	static_assert(!IntegerKind<decltype(HelperFunction)>);
	static_assert(!IntegerKind<Float32>, "Expected other primitive types NOT to satisfy IntegerKind concept.");

	// --- [ TestCase: IntegralKind ] ---
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, Bool8);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, Bool16);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, Bool32);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, Bool64);

	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, Char8);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, Char16);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, Char32);

	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, Int8);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, Int16);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, Int32);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, Int64);

	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, UInt8);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, UInt16);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, UInt32);
	ORION_TEST_FUNDAMENTAL_TYPE(IntegralKind, UInt64);

	static_assert(!IntegralKind<FundamentalTypesScopedEnumHelper>);
	static_assert(!IntegralKind<FundamentalTypesUnscopedEnumHelper>);
	static_assert(!IntegralKind<FundamentalTypesStructHelper>);
	static_assert(!IntegralKind<FundamentalTypesClassHelper>);
	static_assert(!IntegralKind<decltype(HelperFunction)>);
	static_assert(!IntegralKind<Float32>, "Expected other primitive types NOT to satisfy IntegralKind concept.");

	// --- [ TestCase: ArithmeticKind ] ---
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Bool8);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Bool16);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Bool32);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Bool64);

	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Char8);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Char16);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Char32);

	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Int8);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Int16);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Int32);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Int64);

	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, UInt8);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, UInt16);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, UInt32);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, UInt64);

	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Float32);
	ORION_TEST_FUNDAMENTAL_TYPE(ArithmeticKind, Float64);

	static_assert(!ArithmeticKind<FundamentalTypesScopedEnumHelper>);
	static_assert(!ArithmeticKind<FundamentalTypesUnscopedEnumHelper>);
	static_assert(!ArithmeticKind<FundamentalTypesStructHelper>);
	static_assert(!ArithmeticKind<FundamentalTypesClassHelper>);
	static_assert(!ArithmeticKind<decltype(HelperFunction)>);
	static_assert(!ArithmeticKind<void>, "Expected void NOT to satisfy ArithmeticKind concept.");

	// --- [ TestCase: FundamentalKind ] ---
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, void);

	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Bool8);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Bool16);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Bool32);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Bool64);

	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Char8);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Char16);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Char32);

	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Int8);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Int16);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Int32);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Int64);

	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, UInt8);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, UInt16);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, UInt32);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, UInt64);

	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Float32);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, Float64);

	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, FundamentalTypesScopedEnumHelper);
	ORION_TEST_FUNDAMENTAL_TYPE(FundamentalKind, FundamentalTypesUnscopedEnumHelper);

	static_assert(!FundamentalKind<FundamentalTypesStructHelper>);
	static_assert(!FundamentalKind<FundamentalTypesClassHelper>);
	static_assert(!FundamentalKind<decltype(HelperFunction)>);

#undef ORION_TEST_FUNDAMENTAL_TYPE
}  // namespace Orion::Engine::Traits::UT
