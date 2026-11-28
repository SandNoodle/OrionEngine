#include "TestCommon.h"

#include "Core/Standard/Containers/Array.h"
#include "Core/Task/TaskPool.h"

namespace Orion::Engine::Task::UT
{
	class TaskPoolTest : public ::testing::Test
	{
	};

	TEST_F(TaskPoolTest, Constructor_Default)
	{
		TaskPool task_pool{};
		EXPECT_EQ(task_pool.Size(), 0);
		EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);
	}

	TEST_F(TaskPoolTest, Allocate)
	{
		Array<TaskHandle, TaskPool::k_element_count> allocated_tasks = {};
		ASSERT_EQ(allocated_tasks.Size(), TaskPool::k_element_count);

		TaskPool task_pool{};
		EXPECT_EQ(task_pool.Size(), 0);
		EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);

		TaskHandle previous_task = nullptr;
		for (USize index = 0; index < allocated_tasks.Size(); ++index) {
			TaskHandle result_task = task_pool.Allocate();
			EXPECT_TRUE(result_task);
			EXPECT_EQ(task_pool.Size(), index + 1);
			EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);

			EXPECT_NE(previous_task, result_task);
			allocated_tasks[index] = result_task;
			previous_task          = result_task;
		}

		EXPECT_EQ(task_pool.Size(), TaskPool::k_element_count);
		EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);
	}

	TEST_F(TaskPoolTest, Allocate_OverCapacity)
	{
		Array<TaskHandle, TaskPool::k_element_count + 1> allocated_tasks = {};
		ASSERT_EQ(allocated_tasks.Size(), TaskPool::k_element_count + 1);

		TaskPool task_pool{};
		EXPECT_EQ(task_pool.Size(), 0);
		EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);

		TaskHandle previous_task = nullptr;
		for (USize index = 0; index < allocated_tasks.Size() - 1; ++index) {
			TaskHandle result_task = task_pool.Allocate();
			EXPECT_TRUE(result_task);
			EXPECT_EQ(task_pool.Size(), index + 1);
			EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);

			EXPECT_NE(previous_task, result_task);
			allocated_tasks[index] = result_task;
			previous_task          = result_task;
		}

		// Now try to allocate one more, which should fail, because the capacity is full.
		{
			EXPECT_EQ(task_pool.Size(), TaskPool::k_element_count);
			EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);

			TaskHandle task = task_pool.Allocate();
			EXPECT_FALSE(task);
			EXPECT_EQ(task_pool.Size(), TaskPool::k_element_count);
			EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);
		}
	}

	TEST_F(TaskPoolTest, Free)
	{
		Array<TaskHandle, TaskPool::k_element_count> allocated_tasks = {};
		ASSERT_EQ(allocated_tasks.Size(), TaskPool::k_element_count);

		// Allocate tasks.
		TaskPool task_pool{};
		EXPECT_EQ(task_pool.Size(), 0);
		EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);

		TaskHandle previous_task = nullptr;
		for (USize index = 0; index < allocated_tasks.Size(); ++index) {
			TaskHandle result_task = task_pool.Allocate();
			EXPECT_TRUE(result_task);
			EXPECT_EQ(task_pool.Size(), index + 1);
			EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);

			EXPECT_NE(previous_task, result_task);
			allocated_tasks[index] = result_task;
			previous_task          = result_task;
		}

		USize current_size = TaskPool::k_element_count;
		for (USize index = 0; index < allocated_tasks.Size(); ++index) {
			TaskHandle task = allocated_tasks[allocated_tasks.Size() - index - 1];
			EXPECT_TRUE(task);
			EXPECT_EQ(task_pool.Size(), current_size);
			EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);

			task_pool.Free(task);
			--current_size;
			EXPECT_EQ(task_pool.Size(), current_size);
			EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);
		}

		EXPECT_EQ(task_pool.Size(), 0);
		EXPECT_EQ(task_pool.Capacity(), TaskPool::k_element_count);
	}
}  // namespace Orion::Engine::Task::UT
