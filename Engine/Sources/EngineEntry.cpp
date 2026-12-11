#include "EngineEntry.h"

#include "Core/Standard/Containers/String.h"
#include "Core/Standard/Containers/StringView.h"

namespace Orion::Engine
{
	struct CommandLineArguments
	{
		String config_file;
	};

	// NOLINTNEXTLINE(readability-identifier-naming)
	static Memory::ArenaAllocator OEngine_PersistentAllocator{};

	// NOLINTNEXTLINE(readability-identifier-naming)
	OrionEngine* OEngine = nullptr;

	void Initialize(int argc, char** argv) noexcept
	{
		if (!OEngine) {
			OEngine = Memory::AllocateConstruct<OrionEngine>(OEngine_PersistentAllocator);
			ORION_ASSERT(OEngine, "Failed to allocate memory for the main Engine structure.");

			OEngine->Initialize(argc, argv);
		}
	}

	void Shutdown() noexcept
	{
		if (OEngine) [[likely]] {
			OEngine->Shutdown();

			Memory::Free(OEngine_PersistentAllocator, OEngine);
			OEngine_PersistentAllocator.FreeAll();
			OEngine = nullptr;
		}
	}

	void SetApplication(IApplication* application) noexcept
	{
		if (OEngine && application) [[likely]] {
			OEngine->SetApplication(application);
		}
	}

	void Run() noexcept
	{
		if (OEngine) [[likely]] {
			OEngine->Run();
		}
	}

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

	void OrionEngine::Initialize(int argc, char** argv) noexcept
	{
		// -------------------------------------------------------------------------------- //
		// Pre-Initialization: Platform & Memory systems.
		// -------------------------------------------------------------------------------- //
		_persistent_allocator = &OEngine_PersistentAllocator;

		Bool8 is_platform_initialized = Platform::Initialize();
		ORION_ASSERT(is_platform_initialized, "Failed to initialize the underlying Platform.");

		// -------------------------------------------------------------------------------- //
		// Pre-Initialization: Process CLI Arguments.
		// -------------------------------------------------------------------------------- //
		CommandLineArguments command_line_arguments = ParseCommandLineArguments(argc, argv);

		// -------------------------------------------------------------------------------- //
		// Pre-Initialization: Setup underlying Platform.
		// -------------------------------------------------------------------------------- //

		// -------------------------------------------------------------------------------- //
		// Early Initialization: Critical Engine Systems.
		// -------------------------------------------------------------------------------- //
		Bool8 is_logger_initialized = _logger_system.Initialize();
		ORION_ASSERT(is_logger_initialized, "Failed to initialize the LoggerSystem.");

		Bool8 is_task_system_initialized = _task_system.Initialize();
		ORION_ASSERT(is_task_system_initialized, "Failed to initialize the TaskSystem.");

		Bool8 is_filesystem_initialized = _file_system.Initialize();
		ORION_ASSERT(is_filesystem_initialized, "Failed to initialize the FileSystem.");

		// -------------------------------------------------------------------------------- //
		// Early Initialization: Configuration File.
		// -------------------------------------------------------------------------------- //
		// TODO(SandNoodle): Implement & parsing config files.

		// -------------------------------------------------------------------------------- //
		// Initialization: Builtin Engine Systems.
		// -------------------------------------------------------------------------------- //
		Bool8 is_render_device_initialized = _render_device.Initialize();
		ORION_ASSERT(is_render_device_initialized, "Failed to initialize the RenderDevice.");

		// TODO(SandNoodle): Implement Networking system & initialize it here.

		// -------------------------------------------------------------------------------- //
		// Late Initialization: External Engine & User Plugins
		// -------------------------------------------------------------------------------- //
		// TODO(SandNoodle): Implement plugin system & initialize it here.

		// -------------------------------------------------------------------------------- //
		// Late Initialization: Application.
		// -------------------------------------------------------------------------------- //
		if (_application) [[likely]] {
			_application->OnInitialization();
		}
	}

	void OrionEngine::Shutdown() noexcept
	{
		// -------------------------------------------------------------------------------- //
		// Shutdown: Application.
		// -------------------------------------------------------------------------------- //
		if (_application) [[likely]] {
			_application->OnShutdown();
			_application = nullptr;
		}

		// -------------------------------------------------------------------------------- //
		// Shutdown: Builtin Engine Systems.
		// -------------------------------------------------------------------------------- //
		Bool8 is_render_device_deinitialized = _render_device.Shutdown();
		ORION_ASSERT(is_render_device_deinitialized, "Failed to shutdown the RenderDevice.");

		// -------------------------------------------------------------------------------- //
		// Shutdown: Critical Engine Systems.
		// -------------------------------------------------------------------------------- //
		Bool8 is_filesystem_deinitialized = _file_system.Shutdown();
		ORION_ASSERT(is_filesystem_deinitialized, "Failed to shutdown the FileSystem.");

		Bool8 is_task_system_deinitialized = _task_system.Shutdown();
		ORION_ASSERT(is_task_system_deinitialized, "Failed to shutdown the JobSystem.");

		Bool8 is_logger_deinitialized = _logger_system.Shutdown();
		ORION_ASSERT(is_logger_deinitialized, "Failed to shutdown the LoggerSystem.");

		Bool8 is_platform_deinitialized = Platform::Shutdown();
		ORION_ASSERT(is_platform_deinitialized, "Failed to shutdown the underlying Platform.");

		_persistent_allocator = nullptr;
	}

	void OrionEngine::SetApplication(IApplication* application) noexcept
	{
		ORION_ASSERT_DEBUG(application);
		_application = application;
	}

	void OrionEngine::Run() noexcept
	{
		if (!_application) {
			return;
		}

		// TODO(SandNoodle): Make Updates Per Second (UPS) configurable.
		Float64 accumulator           = 0.0;
		Float64 fixed_update_interval = 1.0 / 60.0;
		UInt64 time_clock_frequency   = Platform::GetPlatformInfo().clock_frequency;
		UInt64 time_previous          = Platform::TimeCurrent();
		while (_application->IsRunning()) {
			// ---------------------------------------------------------------------------------------------------------
			// Stage: Calculate current frame time.
			// ---------------------------------------------------------------------------------------------------------
			UInt64 time_current = Platform::TimeCurrent();
			UInt64 time_delta   = time_current - time_previous;
			Float64 frame_time  = static_cast<Float64>(time_delta) / static_cast<Float64>(time_clock_frequency);
			frame_time          = Math::Min(frame_time, 0.25);  // NOTE: Prevent the `spiral of death`.
			time_previous       = time_current;

			// ---------------------------------------------------------------------------------------------------------
			// Stage: Poll inputs.
			// ---------------------------------------------------------------------------------------------------------
			// TODO(SandNoodle): Poll user inputs.

			// ---------------------------------------------------------------------------------------------------------
			// Stage: Run fixed timestep update.
			// ---------------------------------------------------------------------------------------------------------
			accumulator += frame_time;
			while (accumulator >= fixed_update_interval) {
				_application->OnFixedUpdate(static_cast<Float32>(fixed_update_interval));
				accumulator -= fixed_update_interval;
			}

			// ---------------------------------------------------------------------------------------------------------
			// Stage: Run variable timestep update.
			// ---------------------------------------------------------------------------------------------------------
			_application->OnUpdate(static_cast<Float32>(frame_time));

			// ---------------------------------------------------------------------------------------------------------
			// Stage: Render.
			// ---------------------------------------------------------------------------------------------------------
			Float64 alpha = accumulator / fixed_update_interval;
			_application->OnRender(static_cast<Float32>(alpha));
		}
	}
}  // namespace Orion::Engine
