#define RAYPICKER_INLINE
#include "game/interactor/RayPicker.h"
#include "common/EGlobal.h"
#include "engine/graphics/E3DWindow.h"
#include "game/EHouse.h"
#include "game/EIWallPart.h"
#include "game/interactor/CameraManager.h"
#include "game/level/ERLevel.h"

// Wii's name: a wall that the walls-down view hides.
static inline bool IsDown(EInstance *wall)
{
    return ((EIWallPart *)wall)->mWallType[0] == 0x15;
}

// `widen` makes the boxes of the walls one tile long a tile longer at each end.
EInstance *RayPicker::FindClosestArchitectureHit(ESimsCam *camera, u32 x, u32 y, f32 &distance,
                                          eastl::vector<EInstance *, eastl::allocator> &hits, bool widen)
{
    EVec2 screen((f32)x / mScreenWidth, (f32)y / mScreenHeight);
    EVec3 direction;
    _globals.TransformToWorld(screen, direction);
    E3DWindow *window = _globals.GetWin();
    if (!window)
        return 0;
    EVec3 eye(window->mPosition);
    ERLevel *level = _globals.mHouse->mLevel;
    int count = level->mNumInstances;
    EInstance *closest = 0;
    f32 best = 3.4028235e38f;
    for (int i = 0; i < count; i++) {
        EInstance *wall = level->mInstances[i];
        if (!wall->mIsWall || wall->mIsShadow)
            continue;
        EBound3 bounds(*wall->GetBounds());
        f32 at = 3.4028235e38f;
        EVec3 point;
        EVec3 max(bounds.mMax);
        EVec3 min(bounds.mMin);
        if (mMultisampling && widen) {
            f32 width = max.x - min.x;
            f32 depth = max.y - min.y;
            if (width == 1.0f) {
                max.x += 1.0f;
                min.x -= 1.0f;
            } else if (depth == 1.0f) {
                max.y += 1.0f;
                min.y -= 1.0f;
            }
        }
        EBound3 box(min, max);
        bool hit = IntersectRayAABB(eye, direction, box, at, point);
        f32 zero = 0.0f;
        f32 nearPlane = camera->GetNearPlane();
        if (mMultisampling && hit && at != zero && at > nearPlane && !wall->IsHidden() && !IsDown(wall))
            hits.push_back(wall);
        if (hit && at < best && at != 0.0f && at > nearPlane && !wall->IsHidden() && !IsDown(wall)) {
            closest = wall;
            best = at;
            distance = best;
        }
    }
    return closest;
}

EInstance *RayPicker::FindClosestBasedOnBBox(const eastl::vector<EInstance *, eastl::allocator> &instances,
                                      ESimsCam *camera, u32 x, u32 y, f32 &distance, EVec3 &hit)
{
    EVec2 screen((f32)x / mScreenWidth, (f32)y / mScreenHeight);
    EVec3 direction;
    _globals.TransformToWorld(screen, direction);
    E3DWindow *window = _globals.GetWin();
    if (!window)
        return 0;
    EVec3 eye(window->mPosition);
    int count = instances.size();
    EInstance *closest = 0;
    f32 best = 3.4028235e38f;
    for (int i = 0; i < count; i++) {
        EInstance *instance = instances[i];
        EBound3 bounds(*instance->GetBounds());
        f32 at = 3.4028235e38f;
        bool met = IntersectRayAABB(eye, direction, bounds, at, hit);
        f32 zero = 0.0f;
        f32 nearPlane = camera->GetNearPlane();
        if (met && at < best && at != zero && at > nearPlane) {
            best = at;
            closest = instance;
            distance = best;
        }
    }
    return closest;
}
