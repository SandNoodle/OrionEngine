#pragma once

#include "OrionEngine.h"

#include "Application.h"
#include "Core/Console/ConsoleSystem.h"
#include "Core/Log/Logger.h"
#include "Core/Standard/Memory/Allocators/ArenaAllocator.h"
#include "Core/Task/TaskSystem.h"
#include "Platform/FileSystem/FileSystem.h"
#include "Platform/Graphics/RenderDevice.h"

namespace Orion::Engine
{
	// NOLINTNEXTLINE(readability-identifier-naming)
	extern Console::AutoConsoleCommand CMD_Engine_Exit;

	class OrionEngine;

	// NOLINTNEXTLINE(readability-identifier-naming)
	extern OrionEngine* OEngine;

	/// @brief Initializes the base Engine module.
	/// @warning Must be called exactly once!
	void Initialize(int argc, char** argv) noexcept;

	/// @brief Shutdowns the base Engine module.
	/// @warning Must be called exactly once!
	void Shutdown() noexcept;

	/// @brief Hooks \p application to be called by the Engine.
	/// @warning Engine module MUST be initialized before calling this function.
	/// @warning \p application must NOT be null.
	/// @warning Only one application may be run at the same time.
	void SetApplication(IApplication* application) noexcept;

	/// @brief Runs the core Engine's internal loop.
	void Run() noexcept;

	/// @brief Represents TODO
	class OrionEngine final
	{
		public:
		using ThisType = OrionEngine;

		private:
		Memory::ArenaAllocator* _persistent_allocator{ nullptr };

		Bool8 _is_running{ false };

		IApplication* _application{ nullptr };

		Task::TaskSystem _task_system;
		Platform::Graphics::RenderDevice _render_device;
		Platform::FileSystem::FileSystem _file_system;
		Logger::LoggerSystem _logger_system;

		public:
		OrionEngine()                         = default;
		OrionEngine(const ThisType&) noexcept = delete;
		OrionEngine(ThisType&&) noexcept      = delete;
		~OrionEngine()                        = default;

		OrionEngine& operator=(const ThisType&) noexcept = delete;
		OrionEngine& operator=(ThisType&&) noexcept      = delete;

		/// @brief Initializes all the Engine's systems, reads config files, etc.
		/// @warning Must be called exactly once!
		void Initialize(int argc, char** argv) noexcept;

		/// @brief Shutdowns all the Engine's systems, etc.
		/// @warning Must be called exactly once!
		void Shutdown() noexcept;

		/// @brief Hooks \p application to be called by the Engine.
		/// @warning Engine module MUST be initialized before calling this function.
		/// @warning \p application must NOT be null.
		/// @warning Only one application may be run at the same time.
		void SetApplication(IApplication* application) noexcept;

		/// @brief Runs the core Engine's internal loop.
		void Run() noexcept;

		/// @brief Requests the Engine to stop running its internal loop, and execute a graceful shutdown.
		void RequestExit() noexcept;
	};
}  // namespace Orion::Engine
