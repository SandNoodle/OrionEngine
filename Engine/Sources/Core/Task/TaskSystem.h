#pragma once

#include "OrionEngine.h"

#include "Core/Standard/Containers/Vector.h"
#include "Core/Standard/Math/Limits.h"
#include "Core/Standard/Memory/Allocators/ArenaAllocator.h"
#include "Core/Standard/Threads/Atomic.h"
#include "Core/Task/TaskPool.h"
#include "Core/Task/TaskQueue.h"
#include "Platform/Platform.h"

namespace Orion::Engine::Task
{
	namespace Internal
	{
		/// @brief Represents a thread of task execution pinned to a unique CPU's core.
		struct TaskWorkerThread
		{
			Platform::PlatformThreadHandle thread_handle;
			TaskQueue queue;
		};
	}  // namespace Internal

	/// @brief JobSystem is a system responsible for running asynchronous jobs on parallel worker threads.
	class TaskSystem
	{
		public:
		using ThisType = TaskSystem;

		private:
		Vector<Internal::TaskWorkerThread> _worker_threads{};
		Vector<TaskPool*> _task_allocators{};
		Memory::ArenaAllocator _task_allocators_allocator{};
		alignas(ORION_PLATFORM_CACHE_SIZE) Thread::Atomic<USize> _current_update_frame_index;
		alignas(ORION_PLATFORM_CACHE_SIZE) Thread::Atomic<Bool8> _is_running{ false };

		public:
		TaskSystem()                         = default;
		TaskSystem(const ThisType&) noexcept = delete;
		TaskSystem(ThisType&&) noexcept      = delete;
		~TaskSystem()                        = default;

		TaskSystem& operator=(const ThisType&) noexcept = delete;
		TaskSystem& operator=(ThisType&&) noexcept      = delete;

		/// @brief Initializes the JobSystem and prepares it for further use. Spawns threads, etc.
		/// @warning Must be called exactly once!
		[[nodiscard]] Bool8 Initialize() noexcept;

		/// @brief Shutdowns the filesystem. Deinitializes all spawned threads.
		/// @warning Must be called exactly once!
		[[nodiscard]] Bool8 Shutdown() noexcept;

		/// @brief Schedules a new task to be (possibly on executed on the calling thread).
		/// @param[IN, REQUIRED] function Function to be called when executing a task.
		/// @param[IN, OPTIONAL] priority Priority of the task; depending on the priority task might be executed sooner
		/// or later.
		/// @param[IN, OPTIONAL] prerequisites Prerequisite tasks that have to be completed BEFORE this task will be
		/// enqueued.
		/// @returns Returns a valid handle to a task on success, nullptr otherwise.
		TaskHandle Submit(TaskFunction function,
		                  TaskPriority priority                           = TaskPriority::Normal,
		                  std::initializer_list<TaskHandle> prerequisites = {});

		/// @brief Blocks current thread until a given task has finished executing.
		/// @warning \p task MUST be valid, i.e. must NOT be null!
		/// @param[IN, REQUIRED] task Task to be waited on.
		/// @param[IN, OPTIONAL] timeout_in_milliseconds Time in milliseconds to wait for the task's completion.
		/// @returns True if the task has finished executing, false if the timeout occurred.
		Bool8 Wait(TaskHandle task, UInt64 timeout_in_milliseconds = NumericLimits<UInt64>::Max());

		/// @brief Updates the update frame index the Engine is currently on.
		/// @details Used in 'deterministically' selecting worker to steal the tasks from.
		/// @param[IN, REQUIRED] update_frame_index Update frame index the engine is currently on.
		void SetCurrentUpdateFrameIndex(USize update_frame_index) noexcept;

		private:
		void TaskWorkerThreadFunction(USize worker_index) noexcept;

		TaskHandle AllocateTask(USize worker_thread_index, TaskPriority priority) noexcept;
		void DeallocateTask(USize worker_thread_index, TaskHandle task, TaskPriority priority) noexcept;
		Bool8 EnqueueTask(USize worker_thread_index, TaskHandle task, TaskPriority priority) noexcept;
		void ExecuteTask(TaskHandle task) noexcept;

		USize PickVictimIndex(USize local_worker_index) const noexcept;
	};
}  // namespace Orion::Engine::Task
