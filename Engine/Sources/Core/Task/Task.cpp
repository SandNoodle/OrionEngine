#include "Core/Task/Task.h"

#include "Core/Assert.h"
#include "Core/Standard/Utility/MoveAndForward.h"
#include "Platform/Platform.h"

namespace Orion::Engine::Task
{
	Task::Task(TaskFunction function) : _function(Move(function)) {}

	void* Task::operator new(USize size_in_bytes)
	{
		ORION_ASSERT_DEBUG_SLOW(size_in_bytes > 0);
		return Platform::MemoryAllocate(size_in_bytes);
	}

	void Task::operator delete(void* ptr, [[maybe_unused]] USize size_in_bytes)
	{
		ORION_ASSERT_DEBUG_SLOW(ptr);
		ORION_ASSERT_DEBUG_SLOW(size_in_bytes > 0);
		Platform::MemoryFree(ptr);
	}

	TaskHandle Task::Create(TaskFunction function) noexcept
	{
		return new Task(Move(function));
	}

	void Task::Execute() noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(_state.Load() == TaskState::Pending,
		                        "Cannot execute a Task, because it wasn't enqueued (!= TaskState::Pending).");

		SetState(TaskState::Running);
		_function();

		// TODO(SandNoodle): Update prerequisites.
		SetState(TaskState::Finished);
	}

	void Task::SetState(TaskState state) noexcept
	{
		_state.Store(state, Thread::MemoryOrder::SequentiallyConsistent);
	}
}  // namespace Orion::Engine::Task
