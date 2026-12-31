#define RAYPICKER_INLINE inline
#include "game/interactor/RayManipulator.h"

#include "common/EGlobal.h"
#include "game/level/ERLevel.h"
#include "game/animation/SAnimator2.h"
#include "game/ISimInstance.h"
#include "engine/graphics/E3DWindow.h"
#include "common/EBoundSphere.h"
#include "common/EVec3Length.h"
#include "game/EHouse.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/simulator/core/FixedWorld.h"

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

void InteractorModule::RayManipulator::CalculateCameraRotationPoint()
{
    if (mCamera) {
        f32 radius = mCamera->GetCurZoomRatio() + 1.0f;
        radius = 1.0f / radius;
        radius = radius * mMinimumCameraTurnRadius;
        mCameraRotationPoint = GetPositionAlongCamZ(radius + radius);
        ClampPosToLot(mCameraRotationPoint, 0);
    }
}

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

// The end of the wall that is nearer the point, on the ground.
EVec3 InteractorModule::RayManipulator::GetWallCorner(EInstance *wall, const EVec3 &pos)
{
    EVec3 corner;
    EBound3 bounds(*wall->GetBounds());
    EVec3 max(bounds.mMax);
    max.z = 0.0f;
    EVec3 min(bounds.mMin);
    min.z = 0.0f;
    EVec3 at(pos);
    at.z = 0.0f;
    EVec3 a = at - min;
    f32 toMin = MagXY(a);
    EVec3 b = at - max;
    f32 toMax = MagXY(b);
    if (toMin < toMax)
        corner = min;
    else
        corner = max;
    corner.z = 0.0f;
    return corner;
}

// Where the cursor's ray leaves the lot's box, whose floor is the height of the drawn grid.
void InteractorModule::RayManipulator::CastRay()
{
    EVec2 screen(mArrowPos.x / mScreenWidth, mArrowPos.y / mScreenHeight);
    EVec3 direction;
    _globals.TransformToWorld(screen, direction);
    field_0x90 = direction;
    E3DWindow *window = _globals.GetWin();
    if (window) {
        EVec3 eye(window->mPosition);
        EVec3 hit;
        f32 distance = 1000.0f;
        f32 height = (f32)gFixedWorld->GetYSize() - 1.0f;
        f32 width = (f32)gFixedWorld->GetXSize() - 1.0f;
        f32 floor = InteractorVisualizer::s_gridDrawOffset[_globals.mHouse->GetLotNum() - 1];
        EBound3 box(0.0f);
        box.mMin = EVec3(0.0f, 0.0f, floor);
        box.mMax = EVec3(height, width, height);
        RayPicker::IntersectRayAABB(eye, direction, box, distance, hit);
        mFloorPos = hit;
    }
}

// A Sim's box is a metre around its third bone; an object's stands on the ground under it. Both
// then grow to the box of their sphere.
int InteractorModule::RayManipulator::SimInstanceHitAABB(const EVec3 &direction, const EVec3 &from, ISimInstance *instance, EVec3 &hit, f32 &distance)
{
    EBoundSphere sphere;
    EBound3 bounds(0.0f);
    if (instance->mObject->IsPerson()) {
        ESim *sim = (ESim *)instance;
        int loaded = sim->mModelLoaded;
        bool changing = sim->GetIsChangingOutfit();
        if (!loaded || changing)
            return 0;
        EVec3 pos;
        EMat4 mat;
        if (instance->mAnimController.GetNodeCount() > 3) {
            instance->mAnimController.CalcNodeOrient(3, mat);
            pos = *(EVec3 *)mat.m[3];
        } else {
            instance->GetPos(pos);
        }
        EVec3 min(pos.x - 0.5f, pos.y - 0.5f, pos.z - 0.5f);
        EVec3 max(pos.x + 0.5f, pos.y + 0.5f, pos.z + 0.5f);
        bounds.mMin = min;
        bounds.mMax = max;
    } else {
        bounds = *instance->GetBounds();
        f32 height;
        if (ERLevel::FindOuterLotIntersectionDown(*(EVec3 *)instance->mOrient.m[3], 1000.0f, height, (RaycastLastHit *)instance->pad_0x45c)) {
            bounds.mMin.z += height;
            bounds.mMax.z += height;
        }
    }
    bounds.CalcBoundSphere(sphere);
    if (sphere.mRadius < 1.0f)
        sphere.mRadius = 1.0f;
    bounds.Compute(sphere);
    return RayPicker::IntersectRayAABB(from, direction, bounds, distance, hit);
}

// Where a point of the lot is on the screen, for the arrow there; the middle when it is behind
// the camera.
EVec2 InteractorModule::RayManipulator::CalculateArrowPos(const EVec3 &pos)
{
    EVec2 screen(0.5f, 0.5f);
    E3DWindow *window = _globals.GetWin();
    if (!window)
        return screen;
    if (!window->TransformToScreen(pos, screen)) {
        screen.x = mScreenWidth * 0.5f;
        screen.y = mScreenHeight * 0.5f;
        return screen;
    }
    screen.x *= mScreenWidth;
    screen.x = eastl::min(screen.x, mScreenWidth);
    screen.y *= mScreenHeight;
    screen.y = eastl::min(screen.y, mScreenHeight);
    return screen;
}
