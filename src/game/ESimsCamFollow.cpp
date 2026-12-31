#include "game/interactor/CameraManager.h"
#include "common/EGlobal.h"
#include "game/ESimsCamMath.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "game/CameraDirector.h"
#include "game/EHouse.h"
#include "game/ERoom.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"

using namespace InteractorModule;

extern "C" f32 floorf(f32 x);
extern "C" f32 atan2f(f32 y, f32 x);

extern int old_camera_mode; // 0x49A794  Wii's name, a byte there

// Wii: IsUsingDirectControlInteractor, in an unnamed namespace there.
static inline bool IsUsingDirectControlInteractor()
{
    Interactor *interactor = InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    if (!interactor)
        return false;
    return interactor == InteractorManager::GetSingleton()->GetPlayerInteractor(0, 0);
}

// How far from the edge of the lot the target has to stay in blueprint mode, by the zoom. Name ours.
static inline int GetBlueprintMargin(f32 zoom)
{
    int distance = (int)floorf(zoom);
    int margin = 0;
    if (distance >= 5 && distance <= 9)
        margin = 1;
    else if (distance >= 10 && distance <= 14)
        margin = 3;
    else if (distance >= 15 && distance <= 19)
        margin = 4;
    else if (distance >= 20)
        margin = 5;
    return margin;
}

void ESimsCam::FollowPlayerInteractor()
{
    if (mMode == 2) {
        f32 height;
        if (ERLevel::FindOuterLotIntersectionDown(mTarget, 1000.0f, height, &mSimHit)) {
            mSimHeightOverWater = height;
            mTarget.z = height;
        }
        return;
    }
    Interactor *interactor = InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    if (!interactor)
        return;
    EVec3 pos(*interactor->GetPosOutOfLine());
    pos.z = 0.0f;
    if (mMode == kModeStatic) {
        int x = (int)floorf(pos.x);
        int y = (int)floorf(pos.y);
        int maxY = GetFixedWorld()->GetXSize() - 1;
        int maxX = GetFixedWorld()->GetYSize() - 1;
        int margin = GetBlueprintMargin(GetZoom());
        if (x < margin || x > maxX - margin)
            pos.x = mTarget.x;
        if (y < margin || y > maxY - margin)
            pos.y = mTarget.y;
        f32 height = 0.0f;
        f32 lowest = InteractorVisualizer::s_gridDrawOffset[_globals.mHouse->GetLotNum() - 1] + 2.0f;
        if (ERLevel::FindOuterLotIntersectionDown(pos, 1000.0f, height, 0))
            pos.z = height;
        if (pos.z < lowest)
            pos.z = lowest;
        mTarget = pos;
    } else if (!GetQuad(0).IsInQuad(&pos)) {
        EVec3 pinned(pos);
        GetQuad(0).PinToQuad(&pinned);
        EVec3 move = pos - pinned;
        if (Mag(move) > 0.0f) {
            move *= s_newControlParms.mPinRate;
            mTarget += move;
            mActual.mTarget = mTarget;
        }
    }
    mCursorPos = pos;
}

// Keeps in field_0x764 how far the camera is behind the angle it is seen from.
bool ESimsCam::HandlePlayerRotation()
{
    if (old_camera_mode)
        return false;
    if (!IsUsingDirectControlInteractor())
        return false;
    if (__builtin_fabsf(ReadPlayerControllerRotationX()) == 0.0f)
        return false;
    EVec3 dir = mEye - mTarget;
    dir.z = 0.0f;
    NormalizeXY(dir);
    f32 angle = atan2f(-dir.y, -dir.x) * 57.295776f;
    while (angle < 0.0f)
        angle += 360.0f;
    f32 turn = angle - mRotAng;
    if (__builtin_fabsf(turn) > 0.001f) {
        field_0x764 = turn;
        return true;
    }
    return false;
}

void ESimsCam::UpdateWin()
{
    GetWin()->SetViewport(TRect<f32>(0.0f, 0.0f, 1.0f, 1.0f));
    f32 ratio = GetCurZoomRatio();
    f32 fov = mParams->mMaxFov * ratio + mParams->mMinFov * (1.0f - ratio);
    GetWin()->SetProjection(fov * _pGfx->mActualScreenYSize / _pGfx->mActualScreenXSize,
        _pGfx->GetScreenAspect(), GetNearPlane(), mParams->mFarPlane);
    SetWinPos(*GetWin());
    field_0x6f0 = CalRoomId(mEye);
    RoomManager *rooms = GetRoomManager();
    if (rooms && VALIDROOMID(field_0x6f0)) {
        Room *room = rooms->GetRoom(field_0x6f0);
        if (room)
            field_0x6f0 = room->field_0xa;
    }
    if (_globals.mHouse)
        field_0x748 = _globals.mHouse->mWalls->IsRoomWallsOpaque((u16)field_0x6f0, 0)
            && _globals.mHouse->mWalls->IsRoomRoofOpaque((u16)field_0x6f0, 0);
    else
        field_0x748 = 0;
    if (mMode == 2 || (mMode == 0 && mPrevMode == 2))
        return;
    if (_globals.mCameraDirector && _globals.mCameraDirector->IsInControl())
        return;
    EVec3 target(mTarget);
    target.z = 0.0f;
    EVec3 dir = mEye - target;
    dir.z = 0.0f;
    NormalizeFlat(dir);
    f32 scale = s_newControlParms.mQuadScale;
    EVec3 corner;
    corner = target + dir * s_newControlParms.mQuadNear * scale;
    GetQuad(1).SetCorner(1, corner);
    GetQuad(1).SetCorner(0, GetQuad(1).GetCorner(1));
    corner = target + dir * s_newControlParms.mQuadFar * scale;
    GetQuad(1).SetCorner(2, corner);
    GetQuad(1).SetCorner(3, GetQuad(1).GetCorner(2));
    f32 across = dir.x;
    dir.x = dir.y;
    dir.y = -across;
    scale *= 0.5f;
    EVec3 side = dir * s_newControlParms.mQuadNearWidth * scale;
    corner = GetQuad(1).GetCorner(1) - side;
    GetQuad(1).SetCorner(1, corner);
    corner = GetQuad(1).GetCorner(0) + side;
    GetQuad(1).SetCorner(0, corner);
    side = dir * s_newControlParms.mQuadFarWidth * scale;
    corner = GetQuad(1).GetCorner(2) - side;
    GetQuad(1).SetCorner(2, corner);
    corner = GetQuad(1).GetCorner(3) + side;
    GetQuad(1).SetCorner(3, corner);
}
