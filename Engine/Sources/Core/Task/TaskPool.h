#pragma once

#include "OrionEngine.h"

#include "Core/Standard/Containers/Array.h"
#include "Core/Standard/Containers/Bitset.h"
#include "Core/Standard/Threads/Mutex.h"
#include "Core/Task/Task.h"

namespace Orion::Engine::Task
{
	/// @brief Represents the actual underlying fixed-size storage for all the Tasks in the TaskSystem.
	class TaskPool
	{
		public:
		using ThisType = TaskPool;
		using SizeType = USize;

		static constexpr SizeType k_element_count = ORION_TASK_SYSTEM_TASK_POOL_ELEMENT_COUNT;

		private:
		using StorageOccupancyType = Bitset<k_element_count, UInt64>;
		using StorageType          = Array<Task, k_element_count>;

		private:
		StorageOccupancyType _storage_occupancy{};
		StorageType _storage{};
		Thread::Mutex _storage_occupancy_mutex;

		public:
		TaskPool()                = default;
		TaskPool(const ThisType&) = delete;
		TaskPool(ThisType&&)      = delete;
		~TaskPool()               = default;

		TaskPool& operator=(const ThisType&) = delete;
		TaskPool& operator=(ThisType&&)      = delete;

		/// @brief Allocates (and default constructs) a Task in the first empty slot in the TaskPool.
		/// @return Returns pointer to the Task on success, nullptr otherwise.
		[[nodiscard]] TaskHandle Allocate() noexcept;

		/// @brief Deallocates (and destroys) a Task present in the TaskPool.
		/// @warning \p task must NOT be null!
		/// @param[IN, REQUIRED] task Task to be deallocated.
		void Free(TaskHandle task) noexcept;

		/// @brief Returns the amount of elements that can be stored in this TaskPool.
		[[nodiscard]] SizeType Size() const noexcept;

		/// @brief Returns the maximum amount of elements that can be currently stored in this TaskPool.
		[[nodiscard]] SizeType Capacity() const noexcept;
	};
}  // namespace Orion::Engine::Task
