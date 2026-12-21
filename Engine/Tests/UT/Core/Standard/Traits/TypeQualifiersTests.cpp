#include "OrionEngine.h"

#include "Core/Standard/Containers/Function.h"
#include "Core/Standard/Traits/TypeComparison.h"
#include "Core/Standard/Traits/TypeProperties.h"

namespace Orion::Engine::Traits::UT
{
	// --- [ TestCase: RemoveReference ] ---
	static_assert(SameAs<RemoveReference<Float32>, Float32>);
	static_assert(SameAs<RemoveReference<Float32&>, Float32>);
	static_assert(SameAs<RemoveReference<Float32&&>, Float32>);

	// --- [ TestCase: RemoveConst ] ---
	static_assert(SameAs<RemoveConst<Float32>, Float32>);
	static_assert(SameAs<RemoveConst<const Float32>, Float32>);

	// --- [ TestCase: RemoveVolatile ] ---
	static_assert(SameAs<RemoveVolatile<Float32>, Float32>);
	static_assert(SameAs<RemoveVolatile<volatile Float32>, Float32>);

	// --- [ TestCase: RemoveConstVolatile ] ---
	static_assert(SameAs<RemoveConstVolatile<Float32>, Float32>);
	static_assert(SameAs<RemoveConstVolatile<const Float32>, Float32>);
	static_assert(SameAs<RemoveConstVolatile<volatile Float32>, Float32>);
	static_assert(SameAs<RemoveConstVolatile<const volatile Float32>, Float32>);

	// --- [ TestCase: RemoveConstVolatileReference ] ---
	static_assert(SameAs<RemoveConstVolatileReference<Float32>, Float32>);
	static_assert(SameAs<RemoveConstVolatileReference<const Float32>, Float32>);
	static_assert(SameAs<RemoveConstVolatileReference<const Float32&>, Float32>);
	static_assert(SameAs<RemoveConstVolatileReference<const Float32&&>, Float32>);
	static_assert(SameAs<RemoveConstVolatileReference<volatile Float32>, Float32>);
	static_assert(SameAs<RemoveConstVolatileReference<volatile Float32&>, Float32>);
	static_assert(SameAs<RemoveConstVolatileReference<volatile Float32&&>, Float32>);
	static_assert(SameAs<RemoveConstVolatileReference<const volatile Float32>, Float32>);
	static_assert(SameAs<RemoveConstVolatileReference<const volatile Float32&>, Float32>);
	static_assert(SameAs<RemoveConstVolatileReference<const volatile Float32&&>, Float32>);

	// --- [ TestCase: RemovePointer ] ---
	static_assert(SameAs<RemovePointer<Float32>, Float32>);
	static_assert(SameAs<RemovePointer<Float32*>, Float32>);
	static_assert(SameAs<RemovePointer<const Float32*>, Float32>);
	static_assert(SameAs<RemovePointer<volatile Float32*>, Float32>);
	static_assert(SameAs<RemovePointer<const volatile Float32*>, Float32>);

	// --- [ TestCase: AddConst ] ---
	static_assert(SameAs<AddConst<Float32>, const Float32>);
	static_assert(SameAs<AddConst<const Float32>, const Float32>);

	// --- [ TestCase: AddVolatile ] ---
	static_assert(SameAs<AddVolatile<Float32>, volatile Float32>);
	static_assert(SameAs<AddVolatile<volatile Float32>, volatile Float32>);

	// --- [ TestCase: AddConstVolatile ] ---
	static_assert(SameAs<AddConstVolatile<Float32>, const volatile Float32>);
	static_assert(SameAs<AddConstVolatile<const Float32>, const volatile Float32>);
	static_assert(SameAs<AddConstVolatile<volatile Float32>, const volatile Float32>);
	static_assert(SameAs<AddConstVolatile<const volatile Float32>, const volatile Float32>);

	// --- [ TestCase: AddLValueReference ] ---
	static_assert(SameAs<AddLValueReference<Float32>, Float32&>);
	static_assert(SameAs<AddLValueReference<const Float32>, const Float32&>);
	static_assert(SameAs<AddLValueReference<volatile Float32>, volatile Float32&>);
	static_assert(SameAs<AddLValueReference<const volatile Float32>, const volatile Float32&>);

	// --- [ TestCase: AddRValueReference ] ---
	static_assert(SameAs<AddRValueReference<Float32>, Float32&&>);
	static_assert(SameAs<AddRValueReference<const Float32>, const Float32&&>);
	static_assert(SameAs<AddRValueReference<volatile Float32>, volatile Float32&&>);
	static_assert(SameAs<AddRValueReference<const volatile Float32>, const volatile Float32&&>);

	// --- [ TestCase: AddPointer ] ---
	static_assert(SameAs<AddPointer<Float32>, Float32*>);
	static_assert(SameAs<AddPointer<Float32*>, Float32**>);
	static_assert(SameAs<AddPointer<const Float32>, const Float32*>);
	static_assert(SameAs<AddPointer<volatile Float32>, volatile Float32*>);
	static_assert(SameAs<AddPointer<const volatile Float32>, const volatile Float32*>);

	// --- [ TestCase: IsLValueReference ] ---
	static_assert(!IsLValueReference<Float32>);
	static_assert(IsLValueReference<Float32&>);
	static_assert(!IsLValueReference<Float32&&>);

	// --- [ TestCase: IsRValueReference ] ---
	static_assert(!IsRValueReference<Float32>);
	static_assert(!IsRValueReference<Float32&>);
	static_assert(IsRValueReference<Float32&&>);

	// --- [ TestCase: IsVolatile ] ---
	static_assert(!IsVolatile<Float32>);
	static_assert(IsVolatile<volatile Float32>);

	// --- [ TestCase: IsConst ] ---
	static_assert(!IsConst<Float32>);
	static_assert(IsConst<const Float32>);

	// --- [ TestCase: IsPointer ] ---
	static_assert(!IsPointer<Float32>);
	static_assert(IsPointer<Float32*>);

	// --- [ TestCase: IsUnboundedArray ] ---
	static_assert(!IsUnboundedArray<Float32>);
	static_assert(IsUnboundedArray<Float32[]>);
	static_assert(!IsUnboundedArray<Float32[1]>);

	// --- [ TestCase: IsBoundedArray ] ---
	static_assert(!IsBoundedArray<Float32>);
	static_assert(!IsBoundedArray<Float32[0]>);
	static_assert(IsBoundedArray<Float32[1]>);

	// --- [ TestCase: Decay ] ---
	static_assert(SameAs<Decay<Float32>, Float32>);
	static_assert(SameAs<Decay<Float32*>, Float32*>);
	static_assert(SameAs<Decay<Float32[]>, Float32*>);
	static_assert(SameAs<Decay<Float32[1]>, Float32*>);

	using TypeQualifiersHelperFunction  = Function<void()>;
	using TypeQualifiersHelperCFunction = void (*)();
	static_assert(SameAs<Decay<TypeQualifiersHelperFunction>, TypeQualifiersHelperFunction>);
	static_assert(SameAs<Decay<TypeQualifiersHelperCFunction>, TypeQualifiersHelperCFunction>);
	static_assert(!SameAs<Decay<TypeQualifiersHelperFunction>, TypeQualifiersHelperCFunction>);
}  // namespace Orion::Engine::Traits::UT
