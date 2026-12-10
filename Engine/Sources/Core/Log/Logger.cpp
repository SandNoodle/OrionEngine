#include "Core/Log/Logger.h"

#include "Core/Console/ConsoleSystem.h"

namespace Orion::Engine::Logger
{
	// NOLINTNEXTLINE(readability-identifier-naming)
	static Console::AutoConsoleVariable<Bool8> CVAR_LoggerSystemInitialized(
		"Engine.Log.Initialized",
		false,
		"Returns true/false depending on if the LoggerSystem is initialized (or not).",
		"Engine.Log.Initialized <Bool8>",
		Console::ConsoleVariableFlags::Debug | Console::ConsoleVariableFlags::Read);

	Bool8 LoggerSystem::Initialize() noexcept
	{
		if (CVAR_LoggerSystemInitialized.Value()) {
			ORION_LOG_ERROR("[LoggerSystem] Already initialized.");
			return false;
		}

		CVAR_LoggerSystemInitialized.SetValue(true);

		ORION_LOG_INFO("[LoggerSystem] Initialized.");
		return true;
	}

	Bool8 LoggerSystem::Shutdown() noexcept
	{
		if (!CVAR_LoggerSystemInitialized.Value()) {
			ORION_LOG_ERROR("[LoggerSystem] Already shut down.");
			return false;
		}

		ORION_LOG_INFO("[LoggerSystem] Shutting down.");

		CVAR_LoggerSystemInitialized.SetValue(false);

		ORION_LOG_INFO("[LoggerSystem] Shut down.");
		return true;
	}

	void LogMessage([[maybe_unused]] Severity severity,
	                [[maybe_unused]] CString file,
	                [[maybe_unused]] CString function,
	                [[maybe_unused]] Int32 line,
	                [[maybe_unused]] CString format_message,
	                ...) noexcept
	{
		// TODO(SandNoodle): Format the message and pass it to the LoggerSystem.
	}
}  // namespace Orion::Engine::Logger
