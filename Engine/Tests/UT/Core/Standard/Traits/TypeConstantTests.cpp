#include "TestCommon.h"

#include "Core/Standard/Traits/TypeComparison.h"
#include "Core/Standard/Traits/TypeConstant.h"

namespace Orion::Engine::Traits::UT
{
	namespace
	{
		using TypeConstantHelperType = TypeConstant<Float32, 3.14f>;

		class TypeConstantTest : public ::testing::Test
		{
		};
	}  // namespace

	// --- [ TestCase: TypeConstant ] ---
	static_assert(TypeConstantHelperType::k_value == 3.14f);
	static_assert(SameAs<TypeConstantHelperType::ThisType, TypeConstant<Float32, 3.14f>::ThisType>);

	TEST_F(TypeConstantTest, Member_Value)
	{
		EXPECT_EQ(TypeConstantHelperType{}.k_value, 3.14f);
	}

	TEST_F(TypeConstantTest, Operator_Call)
	{
		EXPECT_EQ(TypeConstantHelperType{}.operator()(), 3.14f);
	}
}  // namespace Orion::Engine::Traits::UT
