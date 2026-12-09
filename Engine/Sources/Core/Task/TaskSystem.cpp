#include "Core/Task/TaskSystem.h"

#include "Core/Console/ConsoleSystem.h"
#include "Core/Log/Logger.h"
#include "Core/Standard/Math/Math.h"
#include "Platform/Platform.h"

namespace Orion::Engine::Task
{
	// TODO(SandNoodle): As of writing this comment (2026-12-10), this version of the TaskSystem is quite barebones and
	//                   severally limited. There are several things to be implemented (in a non-exhaustive list):
	//                   1. Waiting on Tasks.
	//                   2. Schedule Task to be deleted at the end of the frame after it finished executing.
	//                   3. Nesting of Tasks - a Task cannot schedule a Task.
	//                   4. Tasks dependencies.
	//                   5. TaskPipes (a chained group of Tasks executed on the same worker thread; name pending).

	// NOLINTNEXTLINE(readability-identifier-naming)
	static Console::AutoConsoleVariable<Bool8> CVAR_TaskSystemInitialized(
		"Engine.Task.Initialized",
		false,
		"Returns true/false depending on if the TaskSystem is initialized (or not).",
		"Engine.Task.Initialized <Bool8>",
		Console::ConsoleVariableFlags::Debug | Console::ConsoleVariableFlags::Read);

	// NOLINTNEXTLINE(readability-identifier-naming)
	static Console::AutoConsoleVariable<UInt32> CVAR_WorkerThreadCount(
		"Engine.Task.WorkerThreadCount",
		0UL,
		"Returns the amount of worker threads the TaskSystem is using (currently).",
		"Engine.Task.WorkerThreadCount <UInt32>",
		Console::ConsoleVariableFlags::Debug | Console::ConsoleVariableFlags::Read);

	// NOLINTNEXTLINE(readability-identifier-naming)
	static Console::AutoConsoleVariable<UInt32> CVAR_WorkerThreadCountMax(
		"Engine.Task.WorkerThreadCountMax",
		0UL,
		"Returns the maximum amount of worker threads the TaskSystem could use (when initializing).",
		"Engine.Task.WorkerThreadCountMax <UInt32>",
		Console::ConsoleVariableFlags::Debug | Console::ConsoleVariableFlags::Read);

	static thread_local USize k_worker_index   = NumericLimits<USize>::Max();
	static thread_local Bool8 k_is_main_thread = true;

	Bool8 TaskSystem::Initialize() noexcept
	{
		if (CVAR_TaskSystemInitialized.Value()) {
			ORION_LOG_ERROR("[TaskSystem] Already initialized.");
			return false;
		}

		ORION_LOG_INFO("[TaskSystem] Initializing...");
		_is_running.Store(true, Thread::MemoryOrder::SequentiallyConsistent);

		Platform::PlatformInfo platform_info = Platform::GetPlatformInfo();
		UInt32 requested_worker_thread_count = Math::Max<UInt32>(1UL, platform_info.logical_processor_count - 1);
		ORION_LOG_INFO("[TaskSystem] Requesting initialization of '{}' worker threads.", requested_worker_thread_count);

		// TODO(SandNoodle): Handle thread affinity of systems with >64 cores correctly.
		// NOTE: Prevent `requested_thread_affinity` from overflowing for systems with insane (>64) amount of cores.
		static constexpr UInt32 k_worker_thread_count_max = 64;
		if (requested_worker_thread_count > k_worker_thread_count_max) {
			ORION_LOG_WARN(
				"[TaskSystem] Initializing '{}' worker threads will cause issues of setting their affinities "
				"correctly, limiting the amount of workers to {}",
				requested_worker_thread_count,
				k_worker_thread_count_max);
			requested_worker_thread_count = k_worker_thread_count_max;
		}

		_worker_threads.AddZeroed(requested_worker_thread_count);
		_task_allocators.AddZeroed(requested_worker_thread_count);
		for (USize index = 0; index < requested_worker_thread_count; ++index) {
			Platform::PlatformThreadHandle thread_handle = Platform::ThreadCreate(
				[index, this](void*) -> void { this->TaskWorkerThreadFunction(index); }, nullptr);
			if (!thread_handle) {
				ORION_LOG_WARN("[TaskSystem] Failed to initialize a worker thread (index={}).", index);
				continue;
			}
			_worker_threads[index].thread_handle = thread_handle;
			_task_allocators[index]              = Memory::AllocateConstruct<TaskPool>(_task_allocators_allocator);

			// NOTE: In order to prevent the underlying platform from arbitrarily reordering/moving our worker threads
			//       between cores - pin each one to a distinct physical CPU core.
			USize requested_thread_affinity = 1UL << index;
			Bool8 is_affinity_set           = Platform::ThreadSetAffinity(thread_handle, requested_thread_affinity);
			if (!is_affinity_set) {
				ORION_LOG_WARN(
					"[TaskSystem] Failed to set the required affinity ('{}') for the worker thread (index={}).",
					requested_thread_affinity,
					index);
			}
		}
		ORION_LOG_INFO("[TaskSystem] Initialized '{}' worker threads.", _worker_threads.Size());

		Bool8 is_initialized = _worker_threads.Size() > 0UL;
		if (is_initialized) {
			ORION_LOG_INFO("[TaskSystem] Initialized.");
		} else {
			_is_running.Store(false);
			ORION_LOG_ERROR("[TaskSystem] Failed to initialize, because no worker threads were created.");
		}

		CVAR_WorkerThreadCount.SetValue(static_cast<UInt32>(_worker_threads.Size()));
		CVAR_WorkerThreadCountMax.SetValue(requested_worker_thread_count);
		CVAR_TaskSystemInitialized.SetValue(is_initialized);

		return is_initialized;
	}

	Bool8 TaskSystem::Shutdown() noexcept
	{
		if (!CVAR_TaskSystemInitialized.Value()) {
			ORION_LOG_ERROR("[TaskSystem] Already shut down.");
			return false;
		}

		ORION_LOG_INFO("[TaskSystem] Shutting down.");
		_is_running.Store(false, Thread::MemoryOrder::SequentiallyConsistent);

		for (USize index = 0; index < _worker_threads.Size(); ++index) {
			Platform::PlatformThreadHandle thread_handle = _worker_threads[index].thread_handle;
			Platform::ThreadJoin(thread_handle);
			Platform::ThreadDestroy(thread_handle);
		}
		_worker_threads.Clear();

		CVAR_WorkerThreadCount.SetValue(0UL);
		CVAR_TaskSystemInitialized.SetValue(false);

		ORION_LOG_INFO("[TaskSystem] Shut down.");
		return true;
	}

	TaskHandle TaskSystem::Submit(TaskFunction function,
	                              TaskPriority priority,
	                              std::initializer_list<Task*> prerequisites)
	{
		ORION_ASSERT_DEBUG_SLOW(function.IsValid());

		USize worker_thread_index = k_is_main_thread ? PickVictimIndex(0) : k_worker_index;
		TaskHandle task           = AllocateTask(worker_thread_index, priority);
		if (!task) [[unlikely]] {
			ORION_LOG_ERROR("[TaskSystem] Failed to allocate storage for a Task (nullptr).");
			return nullptr;
		}

		task->function = Move(function);
		task->state    = TaskState::Created;
		for (TaskHandle prerequisite : prerequisites) {
			ORION_IGNORE_PARAM(prerequisite);
			ORION_NOT_IMPLEMENTED("Waiting for prerequisites is not implemented yet.");
		}

		task->state          = TaskState::Pending;
		Bool8 enqueue_result = EnqueueTask(worker_thread_index, task, priority);
		if (!enqueue_result) [[unlikely]] {
			DeallocateTask(worker_thread_index, task, priority);
			return nullptr;
		}

		return task;
	}

	Bool8 TaskSystem::Wait(TaskHandle task, UInt64 timeout_in_milliseconds)
	{
		ORION_IGNORE_PARAM(task);
		ORION_IGNORE_PARAM(timeout_in_milliseconds);
		ORION_NOT_IMPLEMENTED();
	}

	void TaskSystem::SetCurrentUpdateFrameIndex(USize update_frame_index) noexcept
	{
		_current_update_frame_index.Store(update_frame_index, Thread::MemoryOrder::Release);
	}

	void TaskSystem::TaskWorkerThreadFunction(USize worker_index) noexcept
	{
		k_worker_index   = worker_index;
		k_is_main_thread = false;

		while (_is_running.Load(Thread::MemoryOrder::Relaxed)) {
			TaskHandle task = nullptr;

			// 1. If possible, acquire any pending tasks from the global high-priority queue...
			// TODO(SandNoodle): Implement the high-priority queue.

			// 2. ...if it's not, then prefer worker thread's local deque...
			TaskQueue& local_worker_queue = _worker_threads[worker_index].queue;
			if (task = local_worker_queue.Next(); task) {
				ExecuteTask(task);
				continue;
			}

			// 3. ...and if that one is empty - try to steal a task from another worker thread...
			USize local_worker_index       = k_worker_index;
			USize victim_worker_index      = PickVictimIndex(local_worker_index);
			TaskQueue& victim_worker_queue = _worker_threads[victim_worker_index].queue;
			if (task = victim_worker_queue.Steal(); task) {
				ExecuteTask(task);
				continue;
			}

			// 4. ...no tasks to steal - try to pull a task from the low priority queue...
			// TODO(SandNoodle): Implement the low-priority queue.

			// 5. ...and if that failed, just busy spin until (either) a timeout or worker is woken up.
			// TODO(SandNoodle): Wait/Spin until thread is waken up.
		}
	}

	TaskHandle TaskSystem::AllocateTask(USize worker_thread_index, TaskPriority priority) noexcept
	{
		if (priority == TaskPriority::High) {
			ORION_NOT_IMPLEMENTED("Allocating high priority tasks is not implemented yet.");
			return nullptr;
		}

		if (priority == TaskPriority::Normal) {
			return _task_allocators[worker_thread_index]->Allocate();
		}

		if (priority == TaskPriority::Low) {
			ORION_NOT_IMPLEMENTED("Allocating low priority tasks is not implemented yet.");
			return nullptr;
		}

		ORION_NOT_IMPLEMENTED("Unhandled TaskPriority case.");
		return nullptr;
	}

	void TaskSystem::DeallocateTask(USize worker_thread_index, TaskHandle task, TaskPriority priority) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(task);

		if (priority == TaskPriority::High) {
			ORION_NOT_IMPLEMENTED("Deallocating high priority tasks is not implemented yet");
			return;
		}

		if (priority == TaskPriority::Normal) {
			_task_allocators[worker_thread_index]->Free(task);
			return;
		}

		if (priority == TaskPriority::Low) {
			ORION_NOT_IMPLEMENTED("Deallocating low priority tasks is not implemented yet");
			return;
		}

		ORION_NOT_IMPLEMENTED("Unhandled TaskPriority case.");
	}

	Bool8 TaskSystem::EnqueueTask(USize worker_thread_index, TaskHandle task, TaskPriority priority) noexcept
	{
		ORION_ASSERT_DEBUG_SLOW(task);

		if (priority == TaskPriority::High) {
			ORION_NOT_IMPLEMENTED("Submitting high priority tasks is not implemented yet");
			return true;
		}

		if (priority == TaskPriority::Normal) {
			TaskQueue& local_worker_queue = _worker_threads[worker_thread_index].queue;
			Bool8 result                  = local_worker_queue.Push(task);
			if (!result) [[unlikely]] {
				ORION_LOG_WARN("[TaskSystem] Failed to enqueue a Task, worker's queue is full. (worker_index={}).",
				               worker_thread_index);
			}
			return result;
		}

		if (priority == TaskPriority::Low) {
			ORION_NOT_IMPLEMENTED("Submitting low priority tasks is not implemented yet");
			return true;
		}

		ORION_NOT_IMPLEMENTED("Unhandled TaskPriority case.");
		return false;
	}

	void TaskSystem::ExecuteTask(TaskHandle task) noexcept
	{
		// TODO(SandNoodle): Update all tasks that wait for this one.

		ORION_ASSERT_DEBUG_SLOW(task, "Cannot execute a task, because handle to it is invalid (nullptr)");
		task->state = TaskState::Running;
		task->function();
		task->state = TaskState::Finished;
	}

	USize TaskSystem::PickVictimIndex(USize local_worker_index) const noexcept
	{
		USize worker_threads_count = _worker_threads.Size();
		USize update_frame_offset  = _current_update_frame_index.Load(Thread::MemoryOrder::Acquire);
		USize candidate_index      = (local_worker_index + update_frame_offset) % worker_threads_count;
		if (candidate_index == local_worker_index) [[unlikely]] {
			return (candidate_index + 1) % worker_threads_count;
		}
		return candidate_index;
	}
}  // namespace Orion::Engine::Task
