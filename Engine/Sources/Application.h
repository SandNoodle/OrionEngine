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

		/// @brief Function to be called when application is being initialized by the Engine.
		virtual void OnInitialization() noexcept = 0;

		/// @brief Function to be called when application is being shutdown by the Engine.
		virtual void OnShutdown() noexcept = 0;

		/// @brief Function to be called when variable timestep update occurs.
		/// @param[IN, REQUIRED] delta_time Current time delta of the update.
		virtual void OnUpdate(Float32 delta_time) noexcept = 0;

		/// @brief Function to be called when fixed timestep update occurs.
		/// @param[IN, REQUIRED] delta_time Fixed time delta of the update.
		virtual void OnFixedUpdate(Float32 delta_time) noexcept = 0;

		/// @brief Function to be called when rendering step occurs.
		/// @param[IN, REQUIRED] alpha Represents how far are we between update steps.
		virtual void OnRender(Float32 alpha) noexcept = 0;

		/// @brief Function to be called
		[[nodiscard]] virtual Bool8 IsRunning() const noexcept = 0;
	};
}  // namespace Orion::Engine
