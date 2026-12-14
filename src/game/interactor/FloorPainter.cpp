#include "game/interactor/FloorPainter.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/InteractorInputManager.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/ui/core/CURTarget.h"
#include "common/EGlobal.h"
#include "common/Vector.h"

// Wii: GetSingleton()->GetVisualizer()->DestroyResources(*this). Here both calls stay out of
// line, unlike the other interactors' (the Wii unity file has this code before them).
void InteractorModule::FloorPainter::OnDestroy()
{
    InteractorManager::GetVisualizerOutOfLine()->DestroyResources(*this);
    delete[] mTiles;
    mTiles = 0;
}

// One tile slot per floor in the floor set; OnDestroy frees them.
void InteractorModule::FloorPainter::OnCreate()
{
    InteractorManager::GetVisualizerOutOfLine()->CreateResources(*this);
    mExtents.x = 1.0f;
    mExtents.y = 0.1f;
    mTiles = new FloorTile *[_globals.mFloorSet->size()];
}

// The Wii body, with the input manager, the session close and the camera filter as real
// calls, unlike WallManipulator::OnStop.
void InteractorModule::FloorPainter::OnStop()
{
    if (GetFixedWorld())
        GetFixedWorld()->DestroyFloorUndoBuffer();
    if (BlueprintInteractor::m_blueprintMode)
        SetBlueprintModeInteractorChanging();
    ClearCameraFilter(mPlayer);
    InteractorManager::GetInputManagerOutOfLine()->CloseSessionOutOfLine(mPlayer);
    InteractorResourceSet *set = InteractorManager::GetVisualizerOutOfLine()->GetInteractorResourceSet(this);
    if (set) {
        set->RemoveShader(mShader->mShaderId);
        CURTarget::Instance()->DelVisibilityRef(field_0x64, "FloorPainter::OnStop");
    }
}

void InteractorModule::FloorPainter::PreDraw(InteractorVisualizer &visualizer)
{
    visualizer.PreDraw(*this);
}

void InteractorModule::FloorPainter::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}

// The Wii build also takes commands 0x1D and 0x1E.
void InteractorModule::FloorPainter::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 7:
        mAxis[0].x = value;
        break;
    case 8:
        mAxis[0].y = value;
        break;
    case 15:
        mAxis[1].x = value;
        break;
    case 16:
        mAxis[1].y = value;
        break;
    }
}

// In blueprint mode the direction commands move the cursor twenty units a repeat.
void InteractorModule::FloorPainter::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 9:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].y = 20.0f;
        break;
    case 10:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].y = -20.0f;
        break;
    case 11:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].x = -20.0f;
        break;
    case 12:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].x = 20.0f;
        break;
    }
}
