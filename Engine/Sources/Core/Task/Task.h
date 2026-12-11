#pragma once

#include "OrionEngine.h"

#include "Core/Standard/Containers/Function.h"
#include "Core/Standard/Containers/Vector.h"
#include "Core/Standard/Handle.h"
#include "Core/Standard/Threads/Atomic.h"

namespace Orion::Engine::Task
{
	ORION_DEFINE_OPAQUE_HANDLE_CLASS(Task);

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
	/// @see https://isocpp.org/wiki/faq/freestore-mgmt#delete-this
	/// @see https://eel.is/c++draft/class.free#1
	class alignas(ORION_PLATFORM_CACHE_SIZE) Task final
	{
		public:
		using ThisType = Task;

		private:
		TaskFunction _function{ nullptr };
		Thread::Atomic<TaskState> _state{ TaskState::Created };
		Thread::Atomic<UInt32> _reference_count;
		Vector<TaskHandle> _prerequisites;

		public:
		Task() = default;
		Task(TaskFunction function);
		Task(const ThisType&) noexcept = delete;
		Task(ThisType&&) noexcept      = delete;
		~Task()                        = default;

		Task& operator=(const ThisType&) noexcept = delete;
		Task& operator=(ThisType&&) noexcept      = delete;

		/// @brief TODO
		/// @param [IN, REQUIRED] size_in_bytes
		/// @returns
		void* operator new(USize size_in_bytes);

		/// @brief TODO
		/// @param [IN, REQUIRED] ptr
		/// @param [IN, REQUIRED] size_in_bytes
		void operator delete(void* ptr, USize size_in_bytes);

		/// @brief TODO
		/// @param [IN, REQUIRED] function
		/// @returns
		[[nodiscard]] static TaskHandle Create(TaskFunction function) noexcept;

		/// @brief TODO
		void Execute() noexcept;

		/// @brief TODO
		void SetState(TaskState state) noexcept;
	};
}  // namespace Orion::Engine::Task
