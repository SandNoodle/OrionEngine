#pragma once

#include "OrionEngine.h"

namespace Orion::Engine
{
	/// @brief Represents an access point to the Engine's core loop.
	class IApplication
	{
		public:
		using ThisType = IApplication;

		public:
		virtual ~IApplication() = default;

		/// @brief Function callback to be called by the Engine when application is initialized.
		virtual void OnInitialization() noexcept = 0;

		/// @brief Function callback to be called by the Engine when application is being shutdown.
		virtual void OnShutdown() noexcept = 0;

		/// @brief Function callback to be called by the Engine when variable timestep update occurs.
		/// @param[IN, REQUIRED] delta_time Current time delta of the update.
		virtual void OnUpdate(Float32 delta_time) noexcept = 0;

		/// @brief Function callback to be called by the Engine when fixed timestep update occurs.
		/// @param[IN, REQUIRED] delta_time Fixed time delta of the update.
		virtual void OnFixedUpdate(Float32 delta_time) noexcept = 0;

		/// @brief Function callback to be called by the Engine when rendering step occurs.
		/// @param[IN, REQUIRED] alpha Represents how far are we between update steps.
		virtual void OnRender(Float32 alpha) noexcept = 0;

		/// @brief Function callback to be called by the Engine when checking if application should still for the next
		/// iteration of the Engine's loop.
		[[nodiscard]] virtual Bool8 IsRunning() const noexcept = 0;
	};
}  // namespace Orion::Engine
