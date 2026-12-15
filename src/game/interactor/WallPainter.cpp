#include "game/interactor/WallPainter.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/ui/core/CURTarget.h"
#include "game/simulator/core/FixedWorld.h"

// Wii: ClearCameraFilter and CloseSession are calls; PS2 inlines both, as in
// WallManipulator::OnStop.
void InteractorModule::WallPainter::OnStop()
{
    if (BlueprintInteractor::m_blueprintMode)
        ExitBlueprintMode();
    ClearCameraFilterInline(mPlayer);
    InteractorManager::GetInputManager()->CloseSession(mPlayer);
    CURTarget::Instance()->DelVisibilityRef(field_0x64, "WallPainter::OnStop");
    if (GetFixedWorld())
        GetFixedWorld()->DestroyWallUndoBuffer(0);
}

void InteractorModule::WallPainter::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}
