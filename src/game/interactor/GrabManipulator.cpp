#include "game/interactor/GrabManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/BlueprintInteractor.h"

// Wii: a tail call to ObjectManipulator::OnCreate, inlined on PS2.
void InteractorModule::GrabManipulator::OnCreate()
{
    InteractorManager::GetVisualizer()->CreateResources(*this);
}

// The params are copied whole: PS2's implicit assignment copies the 0x30 bytes and puts the
// vptr word back.
void InteractorModule::GrabManipulator::OnStart(const InteractorParams *params)
{
    mParams = *(const GrabManipulatorParams *)params;
    mSessionName = "GrabManipulator";
    ObjectManipulator::OnStart(params);
    SetBaseCursorState(2);
    if (mParams.mHasPos)
        mPos = mParams.mPos;
    mPlacement.Initialize();
}

// In blueprint mode the direction commands move the object twenty units a repeat.
void InteractorModule::GrabManipulator::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 9:
        if (BlueprintInteractor::m_blueprintMode) {
            mMoved = 1;
            mAxis[0].y = 20.0f;
        }
        break;
    case 10:
        if (BlueprintInteractor::m_blueprintMode) {
            mMoved = 1;
            mAxis[0].y = -20.0f;
        }
        break;
    case 11:
        if (BlueprintInteractor::m_blueprintMode) {
            mMoved = 1;
            mAxis[0].x = -20.0f;
        }
        break;
    case 12:
        if (BlueprintInteractor::m_blueprintMode) {
            mMoved = 1;
            mAxis[0].x = 20.0f;
        }
        break;
    }
}
