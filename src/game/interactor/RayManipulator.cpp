#define RAYPICKER_INLINE inline
#include "game/interactor/RayManipulator.h"

#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/simulator/core/FixedWorld.h"

// The library function: the game calls it here, and a declaration under its own name would be
// taken for the compiler's builtin, which is one abs.s.
extern "C" f32 CallFabsf(f32 x) __asm__("fabsf"); // 0x35D6E8

void InteractorModule::RayManipulator::UpdateObjectGrabOffset(const EVec3 &a)
{
}

// Interactor's version, then the cursor's z over the extents' second word; the Wii build
// writes the same offset.
void InteractorModule::RayManipulator::GetInteractorInfo(InteractorInfo &info)
{
    info.pos.x = mPos.x;
    info.pos.y = mPos.y;
    info.extents = mExtents;
    info.extents.y = mPos.z;
}

int InteractorModule::RayManipulator::AllowCursorNavigate() const
{
    return m_blueprintMode;
}

InteractorModule::RayManipulator::RayManipulator()
    : mFloorPos(0.0f, 0.0f, -1.0f),
      field_0x7c(0.0f, 0.0f, -1.0f),
      field_0x88(0),
      field_0x8c(0),
      field_0x90(0.0f),
      field_0xd8(eastl::allocator("EASTL vector")),
      field_0xe8(eastl::allocator("EASTL vector")),
      field_0xf8(0),
      field_0xfc(eastl::allocator("EASTL vector")),
      field_0x10c(eastl::allocator("EASTL vector")),
      field_0x11c(5.0f),
      mCameraSpeedScaleFactor(2.0f),
      mScreenWidth(640.0f),
      mScreenHeight(448.0f),
      field_0x12c(128),
      field_0x12e(64),
      field_0x130(32),
      field_0x134(10.0f),
      mLotScaleFactor(0.1f),
      mMinimumCameraTurnRadius(6.0f)
{
    mTracker.InitInline(128, 512, 128, 320);
    field_0x184 = 0.0f;
    Initialize();
    ResetCursor();
}

InteractorModule::RayManipulator::~RayManipulator()
{
}

void InteractorModule::RayManipulator::Initialize()
{
    mPicker.SetMultisamplingOn(true);
    ResetCursor();
}

// The middle of the screen.
void InteractorModule::RayManipulator::ResetCursor()
{
    mTracker.SetCursorInline((int)(mScreenWidth * 0.5f), (int)(mScreenHeight * 0.5f));
    field_0x88 = 0;
    mTracker.ResetInline();
}

void InteractorModule::RayManipulator::SetCameraRotationPoint(const EVec3 &point)
{
    mCameraRotationPoint = point;
}

// Whether each stick is centred.
inline void InteractorModule::RayManipulator::ParseControlsInline()
{
    field_0x44 = field_0x48 = 0;
    if (CallFabsf(mAxis[0].x) < ESimsCam::s_newControlParms.mDeadZone
        && CallFabsf(mAxis[0].y) < ESimsCam::s_newControlParms.mDeadZone)
        field_0x44 = 1;
    if (CallFabsf(mAxis[1].x) < ESimsCam::s_newControlParms.mDeadZone
        && CallFabsf(mAxis[1].y) < ESimsCam::s_newControlParms.mDeadZone)
        field_0x48 = 1;
}

void InteractorModule::RayManipulator::ParseControls()
{
    ParseControlsInline();
}

void InteractorModule::RayManipulator::SetNewArrowPosition(const EVec2 &position)
{
    mTracker.SetCursorInline((int)position.x, (int)position.y);
    mArrowPos = position;
}

#ifdef NON_MATCHING
// 22 of 33 words differ: the original assembler's two nops before div.s, and f12 used for the
// whole product where the game keeps it in f0 until the last add.
void InteractorModule::RayManipulator::CalculateCameraRotationPoint()
{
    if (mCamera) {
        f32 radius = 1.0f / (mCamera->GetCurZoomRatio() + 1.0f) * mMinimumCameraTurnRadius;
        mCameraRotationPoint = GetPositionAlongCamZ(radius + radius);
        ClampPosToLot(mCameraRotationPoint, 0);
    }
}
#endif

f32 InteractorModule::RayManipulator::GetCameraSpeedScaledByZoom()
{
    return mCameraSpeedScaleFactor * ((mCamera->GetCurZoomRatio() + 1.0f) * 0.5f);
}

int InteractorModule::RayManipulator::UpdateInteractorOnFloorPosition()
{
    mPos = mFloorPos;
    return 1;
}

EVec2 InteractorModule::RayManipulator::GetArrowPos()
{
    EVec2 position(mArrowPos.x / mScreenWidth, mArrowPos.y / mScreenHeight);
    return position;
}

int InteractorModule::RayManipulator::IsCmdDown(u32 command) const
{
    EController *controller = _pCtrlMan->GetController(mPlayer);
    if (!controller)
        return 0;
    if (InteractorManager::GetInputManager()) {
        InteractorInputManager::InstanceData *session =
            InteractorManager::GetInputManager()->GetSessionData(mPlayer);
        if (session)
            return controller->GetCmdDown(command, session->mFilter);
    }
    return 0;
}

// Keeps a position inside the lot by a fraction of its size, and puts it at the lot's grid
// height.
void InteractorModule::RayManipulator::ClampPosToLot(EVec3 &pos, f32 *scale)
{
    f32 ySize = (f32)gFixedWorld->GetYSize() - 1.0f;
    f32 xSize = (f32)gFixedWorld->GetXSize() - 1.0f;
    f32 margin = scale ? *scale : mLotScaleFactor;
    f32 yMargin = margin * ySize;
    f32 xMargin = margin * xSize;
    f32 yMax = ySize - yMargin;
    f32 yMin = yMargin + 1.0f;
    f32 xMax = xSize - xMargin;
    f32 xMin = xMargin + 1.0f;
    Component(pos, 0) = Component(pos, 0) >= yMin ? (Component(pos, 0) <= yMax ? Component(pos, 0) : yMax) : yMin;
    Component(pos, 1) = Component(pos, 1) >= xMin ? (Component(pos, 1) <= xMax ? Component(pos, 1) : xMax) : xMin;
    Component(pos, 2) = InteractorVisualizer::s_gridDrawOffset[_globals.mHouse->mLot - 1];
}

// A point a distance along the camera's line of sight on the ground plane, from the camera's
// ground position. The sum's height is always 0.
EVec3 InteractorModule::RayManipulator::GetPositionAlongCamZ(f32 distance)
{
    CameraWindow *window = (CameraWindow *)_globals.GetWin();
    if (!window)
        return EVec3(0.0f, 0.0f, 0.0f);
    const EVec3 &camera = window->mCameraPos;
    EVec3 position;
    position.x = camera.x;
    position.y = camera.y;
    position.z = camera.z;
    EMat4 matrix;
    CopyMat4(&matrix, window->mCameraMat);
    EVec3 direction;
    direction = *(EVec3 *)matrix.m[2];
    direction = EVec3(-direction.x, -direction.y, -direction.z);
    direction.z = 0.0f;
    EVec3 result(position.x, position.y, position.z);
    result += EVec3(direction.x * distance, direction.y * distance, direction.z);
    result.z = 0.0f;
    return EVec3(result.x, result.y, result.z);
}

// Steers the cursor by the first stick, and the camera with it.
void InteractorModule::RayManipulator::Update(float seconds)
{
    Interactor::Update(seconds);
    if (field_0x88)
        ResetCursor();
    CastRay();
    CalculateCameraRotationPoint();
    ParseControlsInline();
    int scroll = IsCmdDown(0x14);
    mScrollCamera = scroll;
    EVec2 cursor(0.0f); // unused; the Wii passes its own cursor position here
    mTracker.UpdateInline(mAxis[0], mArrowPos, field_0x17c, scroll);
    if (mScrollCamera)
        CURTarget::Instance()->SetCursorState(0xb);
    else
        CURTarget::Instance()->SetCursorState(mBaseCursorState);
    UpdateCameraPosition();
    UpdateInteractorOnFloorPosition();
}

// Moves the camera's target along the ground by what the tracker passed on of the stick. The
// matrix's first row is the camera's right and its third its line of sight reversed.
void InteractorModule::RayManipulator::UpdateCameraPosition()
{
    CameraWindow *window = (CameraWindow *)_globals.GetWin();
    if (window && mCamera) {
        f32 speed = field_0x134 * _dt;
        f32 x = field_0x17c.x * speed;
        f32 y = field_0x17c.y * speed;
        EMat4 matrix;
        CopyMat4(&matrix, window->mCameraMat);
        EVec3 right;
        EVec3 back;
        right = *(EVec3 *)matrix.m[0];
        back = *(EVec3 *)matrix.m[2];
        f32 scale = GetCameraSpeedScaledByZoom();
        y = -y;
        EVec3 across;
        across = right * (scale * x);
        across.z = 0.0f;
        EVec3 along;
        along = back * (scale * y);
        along.z = 0.0f;
        EVec3 move(across.x + along.x, across.y + along.y, across.z);
        EVec3 target(*mCamera->GetTarget());
        target += move;
        ClampPosToLot(target, 0);
        if (field_0x44 != 1 || field_0x48)
            mCamera->SetTarget(target);
    }
}

void InteractorModule::RayManipulator::UpdateFloorOffset(f32 offset)
{
    field_0x184 = offset;
}
