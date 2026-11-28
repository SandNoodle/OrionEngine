#include "TestCommon.h"

#include "OrionEngine.h"

#include "Core/Standard/Containers/Bitset.h"

namespace Orion::Engine::UT
{
	class BitsetTest : public ::testing::Test
	{
	};

	TEST_F(BitsetTest, Constructor_Default)
	{
		Bitset<7> b{};
		EXPECT_FALSE(b.IsEmpty());
		EXPECT_EQ(b.Size(), 7);
		EXPECT_EQ(b.ByteSize(), sizeof(decltype(b)::StorageType));
		EXPECT_EQ(b.SlotCount(), 1);
	}

	TEST_F(BitsetTest, Constructor_Value)
	{
		Bitset<7> b{ 0b11101 };
		EXPECT_FALSE(b.IsEmpty());
		EXPECT_EQ(b.Size(), 7);
		EXPECT_EQ(b.ByteSize(), sizeof(decltype(b)::StorageType));
		ASSERT_EQ(b.SlotCount(), 1);

		EXPECT_EQ(b.SlotValue(0), 0b11101);
	}

	TEST_F(BitsetTest, Operator_Subscript)
	{
		static constexpr UInt16 k_expected_value = 0b110110101U;

		Bitset<9, UInt16> b{ k_expected_value };
		EXPECT_FALSE(b.IsEmpty());
		EXPECT_EQ(b.Size(), 9);
		EXPECT_EQ(b.ByteSize(), sizeof(decltype(b)::StorageType));
		ASSERT_EQ(b.SlotCount(), 1);
		ASSERT_EQ(b.SlotValue(0), 0b110110101);

		using ValueType = decltype(b)::ValueType;
		for (USize index = 0; index < b.Size(); ++index) {
			ValueType expected_bit = (k_expected_value >> index) & static_cast<ValueType>(1);
			EXPECT_EQ(b[index], expected_bit);
		}
	}

	TEST_F(BitsetTest, Comparison_EmptyBitset)
	{
		Bitset<0> b1{};
		EXPECT_TRUE(b1.IsEmpty());
		EXPECT_EQ(b1.Size(), 0);
		EXPECT_EQ(b1.ByteSize(), 0);
		EXPECT_EQ(b1.SlotCount(), 0);

		Bitset<0> b2{};
		EXPECT_TRUE(b2.IsEmpty());
		EXPECT_EQ(b2.Size(), 0);
		EXPECT_EQ(b2.ByteSize(), 0);
		EXPECT_EQ(b2.SlotCount(), 0);

		ASSERT_EQ(b1, b2);
	}

	TEST_F(BitsetTest, Comparison_NonEmptyBitset)
	{
		Bitset<8> b1{ 0b111 };
		EXPECT_FALSE(b1.IsEmpty());
		EXPECT_EQ(b1.Size(), 8);
		EXPECT_EQ(b1.ByteSize(), sizeof(decltype(b1)::StorageType));
		EXPECT_EQ(b1.SlotCount(), 1);

		Bitset<8> b2{ 0b101 };
		EXPECT_FALSE(b2.IsEmpty());
		EXPECT_EQ(b2.Size(), 8);
		EXPECT_EQ(b2.ByteSize(), sizeof(decltype(b2)::StorageType));
		EXPECT_EQ(b2.SlotCount(), 1);

		Bitset<8> b3{ 0b111 };
		EXPECT_FALSE(b3.IsEmpty());
		EXPECT_EQ(b3.Size(), 8);
		EXPECT_EQ(b3.ByteSize(), sizeof(decltype(b3)::StorageType));
		EXPECT_EQ(b3.SlotCount(), 1);

		ASSERT_NE(b1, b2);
		ASSERT_NE(b2, b3);
		ASSERT_EQ(b1, b3);
	}

	TEST_F(BitsetTest, Fill)
	{
		Bitset<64, UInt16> b{};
		EXPECT_FALSE(b.IsEmpty());
		EXPECT_EQ(b.Size(), 64);
		EXPECT_EQ(b.ByteSize(), b.SlotCount() * sizeof(decltype(b)::StorageType));
		EXPECT_EQ(b.SlotCount(), 4);

		for (USize slot_index = 0; slot_index < b.SlotCount(); ++slot_index) {
			EXPECT_EQ(b.SlotValue(slot_index), NumericLimits<decltype(b)::StorageType>::Min());
		}

		b.Fill(1);

		for (USize slot_index = 0; slot_index < b.SlotCount(); ++slot_index) {
			EXPECT_EQ(b.SlotValue(slot_index), NumericLimits<decltype(b)::StorageType>::Max());
		}
	}

	TEST_F(BitsetTest, Set)
	{
		Bitset<8> b{};
		EXPECT_FALSE(b.IsEmpty());
		EXPECT_EQ(b.Size(), 8);
		EXPECT_EQ(b.ByteSize(), sizeof(decltype(b)::StorageType));
		ASSERT_EQ(b.SlotCount(), 1);

		EXPECT_EQ(b.SlotValue(0), 0b00000000);
		{
			b.Set(1, true);
			EXPECT_EQ(b.SlotValue(0), 0b00000010);
		}

		{
			b.Set(4, true);
			EXPECT_EQ(b.SlotValue(0), 0b00010010);
		}

		{
			b.Set(1, false);
			EXPECT_EQ(b.SlotValue(0), 0b00010000);
		}

		{
			b.Set(4, false);
			EXPECT_EQ(b.SlotValue(0), 0b00000000);
		}
	}
}  // namespace Orion::Engine::UT
