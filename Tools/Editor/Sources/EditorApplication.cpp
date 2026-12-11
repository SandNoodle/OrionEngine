#include "EditorApplication.h"

namespace Orion::Editor
{
	void EditorApplication::OnInitialization() noexcept {}

	void EditorApplication::OnShutdown() noexcept {}

	void EditorApplication::OnFixedUpdate([[maybe_unused]] Float32 delta_time) noexcept {}

	void EditorApplication::OnUpdate([[maybe_unused]] Float32 delta_time) noexcept {}

	void EditorApplication::OnRender([[maybe_unused]] Float32 alpha) noexcept {}

	Bool8 EditorApplication::IsRunning() const noexcept
	{
		return true;
	}
}  // namespace Orion::Editor
