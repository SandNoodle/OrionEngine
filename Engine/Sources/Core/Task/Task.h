#pragma once

#include "OrionEngine.h"

#include "Core/Standard/Containers/Function.h"
#include "Core/Standard/Handle.h"
#include "Core/Standard/Threads/Atomic.h"

namespace Orion::Engine::Task
{
	ORION_DEFINE_OPAQUE_HANDLE(Task);

	/// @brief Represents an execution status of a given Task.
	enum class TaskState : UInt8
	{
		/// @brief Task was just created and is not scheduled for worker to pick it up.
		Created,

		/// @brief Task is waiting for worker to pick it up.
		Pending,

		/// @brief Task is still being executed by the worker.
		Running,

		/// @brief Task has finished executing.
		Finished,
	};

	/// @brief Represents execution priority of a given Task.
	enum class TaskPriority : UInt8
	{
		/// @brief Priority for tasks that should be run periodically.
		/// Example: (Flushing) Loggers, Telemetry, etc.
		Low,

		/// @brief Priority for the most tasks.
		/// Example: Game Logic, AI, Animation, etc.
		Normal,

		/// @brief Priority for task that should be executed as soon as possible.
		/// Example: Graphics, Audio, Physics, Network, etc.
		High,
	};

	/// @brief Represents a function to be executed when processing a Task.
	using TaskFunction = Function<void()>;

	/// @brief Represents a single `unit` of work.
	struct alignas(ORION_PLATFORM_CACHE_SIZE) Task
	{
		TaskFunction function{ nullptr };
		Thread::Atomic<TaskState> state{ TaskState::Created };
	};
}  // namespace Orion::Engine::Task
