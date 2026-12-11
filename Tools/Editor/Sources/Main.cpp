#include "OrionEngine.h"

#include "EngineEntry.h"

#include "EditorApplication.h"

int main(int argc, char** argv)
{
	Orion::Editor::EditorApplication editor_application{};
	Orion::Engine::Initialize(argc, argv);
	Orion::Engine::SetApplication(&editor_application);
	Orion::Engine::Run();
	Orion::Engine::Shutdown();

	return ORION_EXIT_SUCCESS;
}
