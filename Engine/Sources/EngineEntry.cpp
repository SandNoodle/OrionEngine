#include "EngineEntry.h"

#include "Core/Console/ConsoleSystem.h"
#include "Core/Standard/Containers/String.h"
#include "Core/Standard/Containers/StringView.h"

namespace Orion::Engine
{
	// NOLINTNEXTLINE(readability-identifier-naming)
	Console::AutoConsoleCommand CMD_Engine_Exit(
		"Engine.Exit",
		[]([[maybe_unused]] ReadonlySpan<StringView> arguments) -> Console::ConsoleCommandResult {
			// NOTE: Ignore the amount of arguments in this command, because user wishes to exit, and there's no reason
			// to prevent them from doing so (in case of attaching some params accidentally).
			ORION_ASSERT_DEBUG_SLOW(OEngine);
			OEngine->RequestExit();
			return Console::ConsoleCommandResult::Success;
		},
		"Requests the Engine to exit gracefully.",
		"Engine.Exit",
		Console::ConsoleCommandFlags::ReadCall);

	// TODO(SandNoodle): Move this out.
	// NOLINTNEXTLINE(readability-identifier-naming)
	static Console::AutoConsoleVariable<UInt32> CVAR_Render_TargetFps(
		"Engine.Render.TargetFps",
		ORION_RENDER_DEFAULT_TARGET_FPS,
		"Sets Frames Per Second (FPS) from the Renderer to target.",
		"Engine.Render.TargetFps <UInt32>",
		Console::ConsoleVariableFlags::ReadWrite);

	// NOLINTNEXTLINE(readability-identifier-naming)
	static Memory::ArenaAllocator OEngine_PersistentAllocator{};

	// NOLINTNEXTLINE(readability-identifier-naming)
	OrionEngine* OEngine = nullptr;

	struct CommandLineArguments
	{
		String config_file;
	};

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
		_is_running = true;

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
		_is_running = false;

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
		if (!_application) [[unlikely]] {
			return;
		}

		// TODO(SandNoodle): Make Updates Per Second (UPS) configurable.
		Float64 accumulator           = 0.0;
		Float64 fixed_update_interval = 1.0 / 60.0;
		Float64 time_clock_frequency  = static_cast<Float64>(Platform::GetPlatformInfo().clock_frequency);
		UInt64 time_previous          = Platform::TimeCurrent();
		while (_is_running && _application->IsRunning()) {
			// ---------------------------------------------------------------------------------------------------------
			// Stage: Calculate current frame time.
			// ---------------------------------------------------------------------------------------------------------
			UInt64 time_current = Platform::TimeCurrent();
			Float64 delta_time  = static_cast<Float64>(time_current - time_previous) / time_clock_frequency;
			delta_time          = Math::Min(delta_time, 0.25);  // NOTE: Prevent the `spiral of death`.
			time_previous       = time_current;

			// ---------------------------------------------------------------------------------------------------------
			// Stage: Poll inputs.
			// ---------------------------------------------------------------------------------------------------------
			// TODO(SandNoodle): Poll user inputs.

			// ---------------------------------------------------------------------------------------------------------
			// Stage: Run fixed timestep update.
			// ---------------------------------------------------------------------------------------------------------
			accumulator += delta_time;
			while (accumulator >= fixed_update_interval) {
				_application->OnFixedUpdate(static_cast<Float32>(fixed_update_interval));
				accumulator -= fixed_update_interval;
			}

			// ---------------------------------------------------------------------------------------------------------
			// Stage: Run variable timestep update.
			// ---------------------------------------------------------------------------------------------------------
			_application->OnUpdate(static_cast<Float32>(delta_time));

			// ---------------------------------------------------------------------------------------------------------
			// Stage: Render.
			// ---------------------------------------------------------------------------------------------------------
			Float64 alpha = accumulator / fixed_update_interval;
			_application->OnRender(static_cast<Float32>(alpha));

			// ---------------------------------------------------------------------------------------------------------
			// Stage: Framerate limiter.
			// ---------------------------------------------------------------------------------------------------------
			UInt32 frame_rate_target   = CVAR_Render_TargetFps.Value();
			Bool8 has_frame_rate_limit = frame_rate_target > 0;
			if (has_frame_rate_limit) {
				time_current               = Platform::TimeCurrent();
				Float64 frame_time_target  = 1.0 / frame_rate_target;
				Float64 frame_time_elapsed = static_cast<Float64>(time_current - time_previous) / time_clock_frequency;
				if (frame_time_elapsed < frame_rate_target) {
					// NOTE: Convert the sleep duration from seconds to nanoseconds.
					// TODO(SandNoodle): Introduce unit conversion instead of hardcoding this magic number.
					Float64 sleep_duration_nanoseconds = (frame_time_target - frame_time_elapsed) * 1'000'000'000.0;
					Platform::ThreadSleep(static_cast<UInt64>(sleep_duration_nanoseconds));
				}
			}
		}
	}

	void OrionEngine::RequestExit() noexcept
	{
		_is_running = false;
	}
}  // namespace Orion::Engine
