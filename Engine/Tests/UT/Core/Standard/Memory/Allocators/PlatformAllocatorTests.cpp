#include "TestCommon.h"

#include "Core/Standard/Memory/Allocators/PlatformAllocator.h"

namespace Orion::Engine::Memory::UT
{
	namespace
	{
		class PlatformAllocatorTest : public ::testing::Test
		{
			protected:
			PlatformAllocator _allocator;
		};
	}  // namespace

	TEST_F(PlatformAllocatorTest, Simple)
	{
		void* result = _allocator.Allocate(128UL);
		ASSERT_TRUE(result);

		_allocator.Free(result);
		ASSERT_TRUE(result);  // PlatformAllocator does not set the ptr to nullptr.

		// No-op - PlatformAllocator does NOT track memory allocations.
		_allocator.FreeAll();
	}
}  // namespace Orion::Engine::Memory::UT
