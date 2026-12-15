#pragma once

#include "OrionEngine.h"

#include "EngineEntry.h"

namespace Orion::Editor
{
	/// @brief TODO
	class EditorApplication : public Engine::IApplication
	{
		public:
		using ThisType = EditorApplication;

		public:
		~EditorApplication() override = default;

		void OnInitialization() noexcept override;

		void OnShutdown() noexcept override;

		void OnUpdate(Float32 delta_time) noexcept override;

		void OnFixedUpdate(Float32 delta_time) noexcept override;

		void OnRender(Float32 alpha) noexcept override;

		[[nodiscard]] Bool8 IsRunning() const noexcept override;
	};
}  // namespace Orion::Editor
