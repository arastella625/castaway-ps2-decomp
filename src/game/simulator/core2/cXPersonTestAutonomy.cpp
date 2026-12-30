#include "game/simulator/core2/cXPerson.h"

#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/StackElem.h"
#include "game/statemachine/ELiveMode.h"

using namespace InteractorModule;

// 0x1AFA38. Whether the Sim may choose its own actions now; 2 during the intro camera. The
// player's Sim may only when its interactor is autonomous, other selectable Sims only with
// global 0x2F set. The result is 64 bits wide: with an int GCC drops the second `li v0, 1` of
// the free-will case, since the comparison left the same value there.
long cXPerson::TestAutonomy(bool &full)
{
    full = false;
    if (!IsInWorldOutOfLine())
        return 0;
    if (_gd.mLoadInfo->field_0xc)
        return 2;
    if (!GetPersonData(0x11))
        return 0;
    s16 autonomy = GetSimulator()->GetGlobal(0x27);
    switch (autonomy) {
    case 0:
        return 0;
    case 1:
        full = true;
        return 1;
    }
    if (!IsPet() || _globals.mEnablePlayerSelectablePets) {
        InteractorManager *manager = InteractorManager::GetSingleton();
        if (!manager->IsInitialized())
            return 0;
        DirectInteractor *interactor = (DirectInteractor *)manager->GetPlayerInteractor(0, 0);
        if (interactor && _globals.mPlayerPerson == this) {
            if (!interactor->mAutonomous)
                return 0;
        } else if (GetSimulator()->GetGlobal(0x2f) == 0) {
            if (IsSelectableByPlayer())
                return 0;
        }
    }
    full = true;
    return 1;
}

#ifdef NON_MATCHING
// Not matched: 8 of 334 words differ, all in IsIdling, which is inlined twice. The game loads the
// state with lh into v0, tests it for 0, and sign-extends it from 16 bits into v1 for the test
// against 3. GCC drops that extension unless the value went through 64 bits (it keeps no sign
// information for those); then the first test is on a copy extended from 32 bits. Tried: long, int,
// s16 and u16 accessors, one local or two reads, a switch, the narrowing on either test or both.
// Routing_WaitingForStand has the same pair.
extern "C" f32 cosf(f32 x);
extern "C" f32 sinf(f32 x);

#define OBJECT_ERROR_CHECK(condition, code) TREE_CHECK(this, condition, code, return -1)

// Primitive 0x16. The Sim turns towards the camera (1), the stack object (2) or away from it (3):
// a path of three points for the animator to follow, two of them where the Sim is.
long cXPerson::TryLookTowards(StackElem *elem, XPrimParam *param)
{
    if (!IsModelLoaded())
        return 2;
    const s16 *operand = (const s16 *)param;
    switch (operand[0]) {
    case 0:
        return 1;
    case 1: {
        if (!elem->mWaiting) {
            if (!IsIdling())
                return 0;
            mPath.erase(mPath.begin(), mPath.end());
            FTilePt here = GetLocationRef();
            f32 angle = (Globs::pEORGlobals->mCameraAngle + 45.0f) * (3.14159265f * (1.0f / 180.0f));
            EVec2 offset;
            offset.y = -cosf(angle) * 100.0f;
            offset.x = -sinf(angle) * 100.0f;
            FTilePt target((int)offset.x, (int)offset.y);
            target += here;
            mPath.push_back(here);
            mPath.push_back(here);
            mPath.push_back(target);
            SetData(9, 0);
            mAnimator->BeginFollow(0.0f);
            elem->mWaiting = 1;
        }
        long result = mAnimator->FollowOneStep();
        if (result != 2 && !mAnimator->EndFollow())
            result = 2;
        return result;
    }
    case 2:
    case 3: {
        if (!elem->mWaiting) {
            if (!IsIdling())
                return 0;
            cXObject *object = GetObjectFromID(elem->mStackObject);
            OBJECT_ERROR_CHECK(object, 0x15);
            mPath.erase(mPath.begin(), mPath.end());
            FTilePt here = GetLocationRef();
            FTilePt target = object->GetLocationRef();
            if (operand[0] == 3) {
                FTilePt delta = target;
                delta -= here;
                delta *= 2;
                target -= delta;
            }
            mPath.push_back(here);
            mPath.push_back(here);
            mPath.push_back(target);
            SetData(9, 0);
            mAnimator->BeginFollow(0.0f);
            elem->mWaiting = 1;
        }
        long result = mAnimator->FollowOneStep();
        if (result != 2 && !mAnimator->EndFollow())
            result = 2;
        return result;
    }
    default:
        OBJECT_ERROR_CHECK(false, 0x27);
    }
}
#endif
