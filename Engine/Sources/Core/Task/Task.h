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

		/// @brief Allocates and constructs a new Task.
		/// @param [IN, REQUIRED] size_in_bytes Amount of bytes to allocate.
		/// @return Returns pointer to a new task if successful, nullptr otherwise.
		void* operator new(USize size_in_bytes);

		/// @brief Destructs previously allocated Task.
		/// @param [IN, REQUIRED] ptr Pointer to the allocated Task.
		/// @param [IN, REQUIRED] size_in_bytes Amount of bytes to deallocate.
		void operator delete(void* ptr, USize size_in_bytes);

		/// @brief Creates a new Task and associates a given \p function with it.
		/// @param [IN, REQUIRED] function Function to be associated with the Task.
		/// @return Returns a valid handle to the Task if successful, nullptr otherwise.
		[[nodiscard]] static TaskHandle Create(TaskFunction function) noexcept;

		/// @brief Executes the underlying function associated with the Task.
		/// @detail Also sets the TaskState.
		void Execute() noexcept;

		/// @brief Explicitly sets the \p state of the Task.
		/// @param[IN, REQUIRED] state State to be set.
		void SetState(TaskState state) noexcept;
	};
}  // namespace Orion::Engine::Task
