#include "Core/Task/TaskPool.h"

#include "Core/Log/Logger.h"
#include "Core/Standard/Math/Bit.h"
#include "Core/Standard/Math/Limits.h"

namespace Orion::Engine::Task
{
	TaskHandle TaskPool::Allocate() noexcept
	{
		static constexpr SizeType k_invalid_slot_index = NumericLimits<SizeType>::Max();

		if (!_storage_occupancy_mutex.Lock()) {
			ORION_LOG_ERROR("[TaskSystem] Failed to lock a mutex for TaskPool, Task won't be allocated.");
			return nullptr;
		}

		SizeType slot_index = k_invalid_slot_index;
		for (USize index = 0; index < _storage_occupancy.SlotCount(); ++index) {
			Bool8 is_slot_full = _storage_occupancy.SlotValue(index) == StorageOccupancyType::k_full_slot_value;
			if (!is_slot_full) {
				slot_index = index;
				break;
			}
		}

		if (slot_index == k_invalid_slot_index) [[unlikely]] {
			return nullptr;
		}

		StorageOccupancyType::StorageType occupancy_slot       = _storage_occupancy.SlotValue(slot_index);
		StorageOccupancyType::SizeType occupancy_index_in_slot = Math::CountTrailingOnes(occupancy_slot);
		SizeType actual_storage_index = slot_index * _storage_occupancy.SlotCount() + occupancy_index_in_slot;
		_storage_occupancy.Set(actual_storage_index, true);

		if (!_storage_occupancy_mutex.Unlock()) {
			ORION_LOG_ERROR("[TaskSystem] Failed to unlock a mutex for TaskPool.");
			_storage_occupancy.Set(actual_storage_index, true);
			return nullptr;
		}

		Memory::DefaultConstructItems(&_storage[actual_storage_index], 1);

		return &_storage[actual_storage_index];
	}

	void TaskPool::Free(TaskHandle task) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(task, "Cannot deallocate Task, because it is invalid (nullptr).");
		ORION_ASSERT_DEBUG_SLOW(task >= _storage.Data(),
		                        "Cannot deallocate Task, because it does not belong to this TaskPool.");

		SizeType task_index = static_cast<USize>(task - _storage.Data());

		if (!_storage_occupancy_mutex.Lock()) {
			ORION_LOG_ERROR("[TaskSystem] Failed to lock a mutex for TaskPool, Task won't be deallocated.");
			return;
		}

		_storage_occupancy.Set(task_index, false);

		if (!_storage_occupancy_mutex.Unlock()) {
			ORION_LOG_ERROR("[TaskSystem] Failed to unlock a mutex for TaskPool, Task won't be deallocated.");
			_storage_occupancy.Set(task_index, true);
			return;
		}

		Memory::DestructItems(task, 1);
		task = nullptr;  // Invalidate the handle.
	}

	TaskPool::SizeType TaskPool::Size() const noexcept
	{
		SizeType size = 0UL;
		for (SizeType slot_index = 0; slot_index < _storage_occupancy.SlotCount(); ++slot_index) {
			// NOTE: Bitset stores only 1s/0s, so we can just count the number of 1s and get the size that way.
			size += Math::PopCount(_storage_occupancy.SlotValue(slot_index));
		}
		return size;
	}

	TaskPool::SizeType TaskPool::Capacity() const noexcept
	{
		return k_element_count;
	}

}  // namespace Orion::Engine::Task
