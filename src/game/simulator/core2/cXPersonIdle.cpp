#include "game/simulator/core2/cXPerson.h"

#include "common/EGlobal.h"
#include "game/animation/SAnimator2.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/InteractorManager.h"

using namespace InteractorModule;

// Primitive 0x40. Wii's names for the class and its functions; the fields' are ours.
class IdleAnimateParam {
public:
    u8 pad_0x0[2];
    s8 mDecParam;  // 0x02  the parameter that holds the count
    u8 pad_0x3[2];
    u8 mFlags;     // 0x05  bit 1 uses a stack variable for the animation, bit 4 the count is mLoops
    s8 mBehavior;  // 0x06  0 no wait, 1 count ticks, 2 count the animation's loops
    u8 mLoops;     // 0x07

    s8 GetBehavior() const { return mBehavior; }
    s8 GetDecParam() { return mDecParam; }
    u8 GetLiteralLoopCount() { return mLoops; }
    bool GetLoopsStoredInLiteralField() const { return (mFlags >> 4) & 1; }
    bool GetUsesStackVarForAnimID() const { return (mFlags >> 1) & 1; }
};

// Starts the animation, then waits for the count to run out: false the first tick it is 0, or 2,
// come back next tick. The player's Sim under direct control doesn't wait.
long cXPerson::TryIdleAnimate(StackElem *elem, XPrimParam *primParam)
{
    IdleAnimateParam *param = (IdleAnimateParam *)primParam;
    s8 behavior = param->GetBehavior();
    if (!IsModelLoaded())
        return 2;
    int control = 0; // Wii: SAnimator2::GetPlayerControl
    if (((SAnimator2 *)mAnimator)->mAnimFlags & 1)
        control = 1;
    if (control && _globals.mPlayerPerson == this) {
        DirectInteractor *interactor =
            (DirectInteractor *)InteractorManager::GetSingleton()->GetPlayerInteractor(0, 0);
        if (interactor && interactor->pad_0x6c[1] == 1) // Wii: GetControlStatus
            return 1;
    }
    long result = ((SAnimator2 *)mAnimator)->TryIdleAnimate(elem, param);
    if (result == 2)
        return 2;
    if (result == -1)
        return -1;
    if (behavior == 0)
        return 1;
    if (mIdleLoopCount == -0x8000) {
        if (param->GetLoopsStoredInLiteralField()) {
            mIdleLoopCount = param->GetLiteralLoopCount();
        } else {
            TREE_CHECK(this,
                       param->GetDecParam() >= (param->GetUsesStackVarForAnimID() ? 1 : 0) &&
                           param->GetDecParam() < elem->mNumParams,
                       8, return -1);
            mIdleLoopCount = elem->GetParams()[param->GetDecParam()];
        }
    }
    if (mIdleLoopCount == 0) {
        SetData(8, GetData(8) & ~0x40);
        mIdleLoopCount = -0x8000;
        return 1;
    }
    if (behavior == 1) {
        mIdleLoopCount--;
    } else if (behavior == 2) {
        if (mESimPerson) {
            EAnimController *controller = &((ESim *)mESimPerson)->mAnimController;
            if (controller && controller->IsTrackAnimComplete((eTrackFlags)0x20000)) {
                mIdleLoopCount--;
                controller->RestartTrack((eTrackFlags)0x20000);
            }
        }
    }
    return 2;
}

// Ends the current route: its result goes to person data 0x1C, a Sim that asked this one to move
// learns how it went, and the action that moved it leaves its queue.
void cXPerson::CleanUpAfterFinishingRoute(RoutingState state)
{
    u32 spare[4]; // unused; the game's frame has room for it
    XRoute *route = GetCurrentRoute();
    if (mAnimator->IsFollowing())
        mAnimator->EndFollow();
    SetPersonData(0x1c, route->GetResult());
    if (mRoutes.size() == 1) {
        if (GetPersonData(0x13) == 0)
            SetPersonData(0x14, 1);
    }
    SetData(9, 0);
    int id = GetCurrentAction()->GetID();
    if (id) {
        int count = mModule->mPeople.size();
        for (int i = 0; i < count; i++) {
            cXPerson *person = mModule->mPeople[i];
            if (person != this) {
                XRoute *other = person->GetCurrentRoute();
                if (other && other->mMovingPerson == this && other->field_0x98 == id) {
                    other->mMoveSuccess = state == kRoutingSucceeded;
                    other->mMovingPerson = 0;
                    other->field_0x98 = 0;
                }
            }
        }
    }
    if (route->mMovingPerson)
        ((cXPerson *)route->mMovingPerson)->RemoveAction(route->field_0x98);
    if (mRoutes.size())
        mRoutes.pop_back();
}
