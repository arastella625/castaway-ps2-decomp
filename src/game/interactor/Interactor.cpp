#include "game/interactor/Interactor.h"
#include "game/interactor/CameraManager.h"

void InteractorModule::Interactor::OnCommandPressed(InteractorInputManager::InteractorCommand command, float value)
{
}

void InteractorModule::Interactor::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
{
}

void InteractorModule::Interactor::ResetIdleTime()
{
    mIdleTime = 0.0f;
}

void InteractorModule::Interactor::UpdateOverlapIntersection(OverlapData *data)
{
}

void InteractorModule::Interactor::ExecuteObjectActionMenu(cXObject *a)
{
}

void InteractorModule::Interactor::StopInObjectMenu()
{
}

int InteractorModule::Interactor::ChooseAction(Interaction *a)
{
    return 0;
}

void InteractorModule::Interactor::AttachCamera(ESimsCam *value)
{
    mCamera = value;
}

ESimsCam *InteractorModule::Interactor::GetAttachedCamera()
{
    return mCamera;
}

void InteractorModule::Interactor::GetInteractorInfo(InteractorInfo &info)
{
    info.x = mPos.x;
    info.y = mPos.y;
    info.extents = mExtents;
}

void InteractorModule::Interactor::SetExtents(const EVec2 &extents)
{
    mExtents = extents;
}

// The Wii build also handles commands 0x1D and 0x1E (an EVec2 PS2 does not have).
void InteractorModule::Interactor::OnCommandReleased(InteractorInputManager::InteractorCommand command)
{
    if (command == InteractorInputManager::COMMAND_AXIS_0)
        mAxis[0] = EVec2(0.0f);
    else if (command == InteractorInputManager::COMMAND_AXIS_1)
        mAxis[1] = EVec2(0.0f);
}

void InteractorModule::Interactor::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
{
    if (command == InteractorInputManager::COMMAND_AXIS_0)
        mAxis[0] = EVec2(value);
    else if (command == InteractorInputManager::COMMAND_AXIS_1)
        mAxis[1] = EVec2(value);
}

void InteractorModule::Interactor::ResetInputState()
{
    mAxis[0] = mAxis[1] = EVec2(0.0f);
    field_0x48 = 1;
    field_0x44 = 1;
}

// Wider when the camera is zoomed out: 0.35 to 1 with the zoom ratio, 0 with no camera.
float InteractorModule::Interactor::GetSelectionRadius()
{
    ESimsCam *cam = CameraManager::GetSingleton()->GetCamera();
    if (cam)
        return BlendFloat(cam->GetCurZoomRatio(), 0.35f, 1.0f);
    return 0.0f;
}

void InteractorModule::Interactor::UpdateObjectHighlights(EIObjectMan *man)
{
    man->TurnOffAllHighlights(mPlayer);
}

void InteractorModule::Interactor::SnapToPos(const EVec3 &pos)
{
    mSnapPos = pos;
    mSnapPending = 1;
}
