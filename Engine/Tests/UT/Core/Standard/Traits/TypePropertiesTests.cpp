#include "OrionEngine.h"

#include "Core/Standard/Traits/TypeProperties.h"

namespace Orion::Engine::Traits::UT
{
	struct TypePropertiesTrivialHelper
	{
	};

	struct TypePropertiesNonTriviallyConstructibleHelper
	{
		TypePropertiesNonTriviallyConstructibleHelper() = delete;
	};

	struct TypePropertiesNonTriviallyDestructibleHelper
	{
		~TypePropertiesNonTriviallyDestructibleHelper() = delete;
	};

	struct TypePropertiesNonTriviallyCopyableHelper
	{
		using ThisType = TypePropertiesNonTriviallyCopyableHelper;
		TypePropertiesNonTriviallyCopyableHelper(const ThisType&) {}
	};

	struct TypePropertiesNonTriviallyMoveableHelper
	{
		using ThisType = TypePropertiesNonTriviallyMoveableHelper;
		TypePropertiesNonTriviallyMoveableHelper(ThisType&&) noexcept {}
	};

	struct TypePropertiesNonCopyableHelper
	{
		using ThisType = TypePropertiesNonCopyableHelper;

		TypePropertiesNonCopyableHelper(const ThisType&)            = delete;
		TypePropertiesNonCopyableHelper& operator=(const ThisType&) = delete;
	};

	struct TypePropertiesNonMoveableHelper
	{
		using ThisType = TypePropertiesNonMoveableHelper;

		TypePropertiesNonMoveableHelper(ThisType&&) noexcept            = delete;
		TypePropertiesNonMoveableHelper& operator=(ThisType&&) noexcept = delete;
	};

	// --- [ TestCase: IsTriviallyConstructible ] ---
	static_assert(IsTriviallyConstructible<TypePropertiesTrivialHelper>);
	static_assert(!IsTriviallyConstructible<TypePropertiesNonTriviallyConstructibleHelper>);
	static_assert(!IsTriviallyConstructible<TypePropertiesNonTriviallyDestructibleHelper>);
	static_assert(!IsTriviallyConstructible<TypePropertiesNonTriviallyCopyableHelper>);
	static_assert(!IsTriviallyConstructible<TypePropertiesNonTriviallyMoveableHelper>);
	static_assert(!IsTriviallyConstructible<TypePropertiesNonCopyableHelper>);
	static_assert(!IsTriviallyConstructible<TypePropertiesNonMoveableHelper>);

	// --- [ TestCase: IsTriviallyCopyable ] ---
	static_assert(IsTriviallyCopyable<TypePropertiesTrivialHelper>);
	static_assert(IsTriviallyCopyable<TypePropertiesNonTriviallyConstructibleHelper>);
	static_assert(IsTriviallyCopyable<TypePropertiesNonTriviallyDestructibleHelper>);
	static_assert(!IsTriviallyCopyable<TypePropertiesNonTriviallyCopyableHelper>);
	static_assert(!IsTriviallyCopyable<TypePropertiesNonTriviallyMoveableHelper>);
	static_assert(IsTriviallyCopyable<TypePropertiesNonCopyableHelper>);
	static_assert(IsTriviallyCopyable<TypePropertiesNonMoveableHelper>);

	// --- [ TestCase: IsTriviallyDestructible ] ---
	static_assert(IsTriviallyDestructible<TypePropertiesTrivialHelper>);
	static_assert(IsTriviallyDestructible<TypePropertiesNonTriviallyConstructibleHelper>);
	static_assert(!IsTriviallyDestructible<TypePropertiesNonTriviallyDestructibleHelper>);
	static_assert(IsTriviallyDestructible<TypePropertiesNonTriviallyCopyableHelper>);
	static_assert(IsTriviallyDestructible<TypePropertiesNonTriviallyMoveableHelper>);
	static_assert(IsTriviallyDestructible<TypePropertiesNonCopyableHelper>);
	static_assert(IsTriviallyDestructible<TypePropertiesNonMoveableHelper>);

	// --- [ TestCase: IsConstructible ] ---
	static_assert(IsConstructible<TypePropertiesTrivialHelper>);
	static_assert(!IsConstructible<TypePropertiesNonTriviallyConstructibleHelper>);
	static_assert(!IsConstructible<TypePropertiesNonTriviallyDestructibleHelper>);
	static_assert(!IsConstructible<TypePropertiesNonTriviallyCopyableHelper>);
	static_assert(!IsConstructible<TypePropertiesNonTriviallyMoveableHelper>);
	static_assert(!IsConstructible<TypePropertiesNonCopyableHelper>);
	static_assert(!IsConstructible<TypePropertiesNonMoveableHelper>);

	// --- [ TestCase: IsCopyConstructible ] ---
	static_assert(IsCopyConstructible<TypePropertiesTrivialHelper>);
	static_assert(IsCopyConstructible<TypePropertiesNonTriviallyConstructibleHelper>);
	static_assert(!IsCopyConstructible<TypePropertiesNonTriviallyDestructibleHelper>);
	static_assert(IsCopyConstructible<TypePropertiesNonTriviallyCopyableHelper>);
	static_assert(!IsCopyConstructible<TypePropertiesNonTriviallyMoveableHelper>);
	static_assert(!IsCopyConstructible<TypePropertiesNonCopyableHelper>);
	static_assert(!IsCopyConstructible<TypePropertiesNonMoveableHelper>);

	// --- [ TestCase: IsMoveConstructible ] ---
	static_assert(IsMoveConstructible<TypePropertiesTrivialHelper>);
	static_assert(IsMoveConstructible<TypePropertiesNonTriviallyConstructibleHelper>);
	static_assert(!IsMoveConstructible<TypePropertiesNonTriviallyDestructibleHelper>);
	static_assert(IsMoveConstructible<TypePropertiesNonTriviallyCopyableHelper>);
	static_assert(!IsMoveConstructible<TypePropertiesNonTriviallyMoveableHelper>);
	static_assert(!IsMoveConstructible<TypePropertiesNonCopyableHelper>);
	static_assert(!IsMoveConstructible<TypePropertiesNonMoveableHelper>);

	// --- [ TestCase: IsZeroConstructible ] ---
	static_assert(!IsZeroConstructible<TypePropertiesTrivialHelper>);
	static_assert(!IsZeroConstructible<TypePropertiesNonTriviallyConstructibleHelper>);
	static_assert(!IsZeroConstructible<TypePropertiesNonTriviallyDestructibleHelper>);
	static_assert(!IsZeroConstructible<TypePropertiesNonTriviallyCopyableHelper>);
	static_assert(!IsZeroConstructible<TypePropertiesNonTriviallyMoveableHelper>);
	static_assert(!IsZeroConstructible<TypePropertiesNonCopyableHelper>);
	static_assert(!IsZeroConstructible<TypePropertiesNonMoveableHelper>);

	// --- [ TestCase: IsBitwiseComparable ] ---
	static_assert(!IsBitwiseComparable<TypePropertiesTrivialHelper>);
	static_assert(!IsBitwiseComparable<TypePropertiesNonTriviallyConstructibleHelper>);
	static_assert(!IsBitwiseComparable<TypePropertiesNonTriviallyDestructibleHelper>);
	static_assert(!IsBitwiseComparable<TypePropertiesNonTriviallyCopyableHelper>);
	static_assert(!IsBitwiseComparable<TypePropertiesNonTriviallyMoveableHelper>);
	static_assert(!IsBitwiseComparable<TypePropertiesNonCopyableHelper>);
	static_assert(!IsBitwiseComparable<TypePropertiesNonMoveableHelper>);

	// --- [ TestCase: IsBitwiseComparable ] ---
	static_assert(IsAssignable<TypePropertiesTrivialHelper, TypePropertiesTrivialHelper>);
	static_assert(
		IsAssignable<TypePropertiesNonTriviallyConstructibleHelper, TypePropertiesNonTriviallyConstructibleHelper>);
	static_assert(
		IsAssignable<TypePropertiesNonTriviallyDestructibleHelper, TypePropertiesNonTriviallyDestructibleHelper>);
	static_assert(IsAssignable<TypePropertiesNonTriviallyCopyableHelper, TypePropertiesNonTriviallyCopyableHelper>);
	static_assert(!IsAssignable<TypePropertiesNonTriviallyMoveableHelper, TypePropertiesNonTriviallyMoveableHelper>);
	static_assert(!IsAssignable<TypePropertiesNonCopyableHelper, TypePropertiesNonCopyableHelper>);
	static_assert(!IsAssignable<TypePropertiesNonMoveableHelper, TypePropertiesNonMoveableHelper>);

	// --- [ TestCase: IsCopyAssignable ] ---
	static_assert(IsCopyAssignable<TypePropertiesTrivialHelper>);
	static_assert(IsCopyAssignable<TypePropertiesNonTriviallyConstructibleHelper>);
	static_assert(IsCopyAssignable<TypePropertiesNonTriviallyDestructibleHelper>);
	static_assert(IsCopyAssignable<TypePropertiesNonTriviallyCopyableHelper>);
	static_assert(!IsCopyAssignable<TypePropertiesNonTriviallyMoveableHelper>);
	static_assert(!IsCopyAssignable<TypePropertiesNonCopyableHelper>);
	static_assert(!IsCopyAssignable<TypePropertiesNonMoveableHelper>);

	// --- [ TestCase: IsMoveAssignable ] ---
	static_assert(IsMoveAssignable<TypePropertiesTrivialHelper>);
	static_assert(IsMoveAssignable<TypePropertiesNonTriviallyConstructibleHelper>);
	static_assert(IsMoveAssignable<TypePropertiesNonTriviallyDestructibleHelper>);
	static_assert(IsMoveAssignable<TypePropertiesNonTriviallyCopyableHelper>);
	static_assert(!IsMoveAssignable<TypePropertiesNonTriviallyMoveableHelper>);
	static_assert(!IsMoveAssignable<TypePropertiesNonCopyableHelper>);
	static_assert(!IsMoveAssignable<TypePropertiesNonMoveableHelper>);
}  // namespace Orion::Engine::Traits::UT
