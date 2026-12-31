#include "common/EBound3.h"
#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "engine/graphics/E3DWindow.h"
#include "game/EHouse.h"
#include "game/EIWallPart.h"
#include "game/animation/SAnimator2.h"
#include "game/interactor/RayPicker.h"
#include "game/level/ERLevel.h"

// SAnimator2's questions about the walls between a Sim and the camera.

// A box from its two corners. Name ours.
struct Bounds : public EBound3 {
    Bounds(const EVec3 &min, const EVec3 &max)
    {
        mMin = min;
        mMax = max;
    }
};

// The first solid wall from the camera along `dir`, and how far away it is. Only walls with a corner
// nearer than `range`, a square, count.
EIWallPart *SAnimator2::FindClosestWall(const EVec3 &dir, f32 &distance, E3DWindow *window, f32 range)
{
    EVec3 pos(window->mPosition);
    ERLevel *level = _globals.mHouse->GetRLevel();
    int count = level->mNumInstances;
    EIWallPart *closest = 0;
    f32 best = 3.4028235e38f;
    distance = best;
    if (s_bwallArrayDirty) {
        s_wallPartArray.clear();
        for (int i = 0; i < count; i++) {
            EInstance *part = level->mInstances[i];
            if (part->mIsWall && !part->mIsShadow && !((EIWallPart *)part)->mHasWindow && !((EIWallPart *)part)->IsDiagonal())
                s_wallPartArray.push_back((EIWallPart *)part);
        }
        s_bwallArrayDirty = 0;
    }
    int walls = s_wallPartArray.size();
    for (int j = 0; j < walls; j++) {
        EIWallPart *part = s_wallPartArray[j];
        EBound3 box(*part->GetBounds());
        bool far = (box.mMin - pos).MagSq() >= range && (box.mMax - pos).MagSq() >= range;
        if (!far) {
            f32 hit = 3.4028235e38f;
            EVec3 point;
            EVec3 max(box.mMax);
            EVec3 min(box.mMin);
            Bounds bounds(min, max);
            bool met = RayPicker::IntersectRayAABB(pos, dir, bounds, hit, point);
            f32 zero = 0.0f;
            if (met && hit < best && hit != zero && hit > zero && !part->IsHidden() && part->IsOpaque()) {
                best = hit;
                closest = part;
                distance = best;
            }
        }
    }
    return closest;
}

static inline const EVec3 &GetPosition(E3DWindow *window)
{
    return window->mPosition;
}

// Puts the point at head height.
bool SAnimator2::IsSimOccluded(E3DWindow *window, EVec3 &pos)
{
    pos.z = 2.0f;
    EVec3 to = pos - GetPosition(window);
    f32 distance;
    f32 length = to.MagSq();
    length = fastsqrtf(length);
    EVec3 dir(to);
    Normalize(dir);
    FindClosestWall(dir, distance, window, to.MagSq());
    if (length < 1.0f + distance)
        return false;
    return true;
}
