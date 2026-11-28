#include "EngineEntry.h"

#include "Core/Log/Logger.h"
#include "Core/Standard/Containers/String.h"
#include "Core/Standard/Containers/StringView.h"
#include "Core/Standard/Memory/Allocators/Allocator.h"
#include "Core/Standard/Memory/Allocators/ArenaAllocator.h"
#include "Core/Task/TaskSystem.h"
#include "Platform/FileSystem/FileSystem.h"
#include "Platform/Graphics/RenderDevice.h"

namespace Orion::Engine
{
	struct CommandLineArguments
	{
		String config_file;
	};

	class Engine
	{
		public:
		Memory::ArenaAllocator* allocator_persistent = nullptr;

		Logger::LoggerSystem logger_system;
		Task::TaskSystem task_system;
		Platform::FileSystem::FileSystem file_system;
		Platform::Graphics::RenderDevice render_device;
	};

	// NOLINTNEXTLINE(readability-identifier-naming)
	static Memory::ArenaAllocator OEngine_PersistentAllocator{};

	// NOLINTNEXTLINE(readability-identifier-naming)
	static Engine* OEngine = nullptr;

	/// @brief Parses CLI arguments while skipping the first argument (Application's executable).
	static constexpr CommandLineArguments ParseCommandLineArguments(int argc, char** argv) noexcept
	{
		CommandLineArguments arguments;
		arguments.config_file = String("OrionEngine.ini");

		USize argument_count = static_cast<USize>(argc);
		if (argument_count < 2) {
			return arguments;
		}

		for (USize argument_index = 1; argument_index < argument_count; ++argument_index) {
			StringView current_argument_name = StringView(argv[argument_index]);

			// NOLINTNEXTLINE(readability-identifier-naming)
			auto IsArgument = [current_argument_name](CString argument_name) -> Bool8 {
				return current_argument_name == StringView(argument_name);
			};

			// NOLINTNEXTLINE(readability-identifier-naming)
			auto HasLeastArgumentsLeft = [argument_index, argument_count](USize count) -> Bool8 {
				return argument_index + count <= argument_count;
			};

			if (IsArgument("--config") && HasLeastArgumentsLeft(1)) {
				arguments.config_file = String(argv[++argument_index]);
				continue;
			}
		}
		return arguments;
	}

	void Initialize(int argc, char** argv) noexcept
	{
		// -------------------------------------------------------------------------------- //
		// Pre-Initialization: Process CLI Arguments
		// -------------------------------------------------------------------------------- //
		CommandLineArguments command_line_arguments = ParseCommandLineArguments(argc, argv);

		// -------------------------------------------------------------------------------- //
		// Early Initialization: Critical Engine Systems.
		// -------------------------------------------------------------------------------- //
		OEngine                       = Memory::AllocateConstruct<Engine>(OEngine_PersistentAllocator);
		OEngine->allocator_persistent = &OEngine_PersistentAllocator;
		ORION_ASSERT(OEngine, "Failed to initialize the base Engine module.");

		Bool8 is_logger_initialized = OEngine->logger_system.Initialize();
		ORION_ASSERT(is_logger_initialized, "Failed to initialize the LoggerSystem.");

		Bool8 is_filesystem_initialized = OEngine->file_system.Initialize();
		ORION_ASSERT(is_filesystem_initialized, "Failed to initialize the FileSystem.");

		Bool8 is_task_system_initialized = OEngine->task_system.Initialize();
		ORION_ASSERT(is_task_system_initialized, "Failed to initialize the TaskSystem.");

		// -------------------------------------------------------------------------------- //
		// Early Initialization: Configuration File.
		// -------------------------------------------------------------------------------- //
		// TODO(SandNoodle): Implement & parsing config files.

		// -------------------------------------------------------------------------------- //
		// Initialization: Builtin Engine Systems.
		// -------------------------------------------------------------------------------- //
		Bool8 is_render_device_initialized = OEngine->render_device.Initialize();
		ORION_ASSERT(is_render_device_initialized, "Failed to initialize the RenderDevice.");

		// TODO(SandNoodle): Implement Networking system & initialize it here.

		// -------------------------------------------------------------------------------- //
		// Late Initialization: External Engine & User Plugins
		// -------------------------------------------------------------------------------- //
		// TODO(SandNoodle): Implement plugin system & initialize it here.
	}

	void Shutdown() noexcept
	{
		// -------------------------------------------------------------------------------- //
		// Shutdown: Builtin Engine Systems.
		// -------------------------------------------------------------------------------- //
		Bool8 is_render_device_deinitialized = OEngine->render_device.Shutdown();
		ORION_ASSERT(is_render_device_deinitialized, "Failed to shutdown the RenderDevice.");

		// -------------------------------------------------------------------------------- //
		// Shutdown: Critical Engine Systems.
		// -------------------------------------------------------------------------------- //
		Bool8 is_task_system_deinitialized = OEngine->task_system.Shutdown();
		ORION_ASSERT(is_task_system_deinitialized, "Failed to shutdown the JobSystem.");

		Bool8 is_filesystem_deinitialized = OEngine->file_system.Shutdown();
		ORION_ASSERT(is_filesystem_deinitialized, "Failed to shutdown the FileSystem.");

		Bool8 is_logger_deinitialized = OEngine->logger_system.Shutdown();
		ORION_ASSERT(is_logger_deinitialized, "Failed to shutdown the LoggerSystem.");

		// -------------------------------------------------------------------------------- //
		// Shutdown:
		// -------------------------------------------------------------------------------- //
		Memory::Free(OEngine_PersistentAllocator, OEngine);
		OEngine_PersistentAllocator.FreeAll();
		OEngine->allocator_persistent = nullptr;
		OEngine                       = nullptr;
	}
}  // namespace Orion::Engine
