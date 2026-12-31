#define INTERACTOR_DESTRUCTOR_OUT_OF_LINE // the copy at 0x175880
#include "game/interactor/Interactor.h"
#include "game/interactor/CameraManager.h"

InteractorModule::Interactor::Interactor()
    : mPlayer(0),
      mCamera(0),
      mPos(0.0f),
      mLastPos(0.0f),
      mSnapPos(0.0f),
      mSnapPending(0),
      field_0x30(0),
      field_0x4c(0),
      mExtents(0.0f),
      mIdleTime(0.0f),
      mInterestFade(0),
      mBaseCursorState(0),
      field_0x64(0)
{
    mAxis[0] = mAxis[1] = EVec2(0.0f);
    field_0x44 = field_0x48 = 0;
}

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
    info.pos.x = mPos.x;
    info.pos.y = mPos.y;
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

int InteractorModule::Interactor::EitherStickCentered() const
{
    return field_0x44 || field_0x48;
}

void InteractorModule::Interactor::SetBaseCursorStateOutOfLine(int state)
{
    mBaseCursorState = state;
}

const char *InteractorModule::Debug_GetNameFromCommand(InteractorInputManager::InteractorCommand command)
{
    switch (command) {
    case -1:
        return "InteractorInputManager::EICMD_INVALID";
    case 0:
        return "InteractorInputManager::EICMD_ACCEPT_1";
    case 1:
        return "InteractorInputManager::EICMD_ACCEPT_2";
    case 4:
        return "InteractorInputManager::EICMD_CANCEL";
    case 5:
        return "InteractorInputManager::EICMD_CURSOR_ROTATE_CW";
    case 6:
        return "InteractorInputManager::EICMD_CURSOR_ROTATE_CCW";
    case 7:
        return "InteractorInputManager::EICMD_CURSOR_TRANSLATE_X";
    case 8:
        return "InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y";
    case 13:
        return "InteractorInputManager::EICMD_CAMERA_ROTATE_CW";
    case 14:
        return "InteractorInputManager::EICMD_CAMERA_ROTATE_CCW";
    case 15:
        return "InteractorInputManager::EICMD_CAMERA_TRANSLATE_X";
    case 16:
        return "InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y";
    }
    return "InteractorInputManager::unknown cmd";
}

// Update's copy.
void InteractorModule::Interactor::UpdateOutOfLine(float seconds)
{
    mLastPos = mPos;
    g_pyramidFade.SetInterestFade(mInterestFade);
}

EVec3 *InteractorModule::Interactor::GetPosOutOfLine()
{
    return &mPos;
}

InteractorModule::Interactor::~Interactor()
{
}
