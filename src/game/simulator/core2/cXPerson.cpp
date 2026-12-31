#include "game/simulator/core2/cXPerson.h"
#include "game/ui/targets/tsc5/ActionMenu.h"
#include "engine/graphics/ERShader.h"

#include "game/GameData.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/CCollisionGrid.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core2/ObjTestSim.h"

#include "game/animation/SAnimator2.h"

// Primitive 0x2d.
class GotoRoutingSlotParam {
public:
    s16 mData;  // 0x00
    s16 mType;  // 0x02  0 mData is a parameter, 1 a slot, 2 a global slot
    u8 mFlags;  // 0x04  bit 0 no failure trees

    bool GetAllowFailureTrees() const { return (mFlags & 1) ^ 1; }
};

u32 cXPerson::ReconType()
{
    return 0x50455253;
}

// The route's state lives in the frame, so a node comes back here each tick until it ends.
long cXPerson::TryGotoRoutingSlot(StackElem *elem, XPrimParam *primParam)
{
    GotoRoutingSlotParam *param = (GotoRoutingSlotParam *)primParam;
    if (!IsModelLoaded())
        return 2;
    cXObject *object = GetObjectFromID(elem->mStackObject);
    if (elem->mWaiting == 0) {
        RoutingSlot *slot;
        int index;
        ((SAnimator2 *)mAnimator)->EnableSmoothRoute();
        TREE_CHECK(this, object, 0x35, return -1);
        if (param->mType == 0) {
            TREE_CHECK(this, param->mData >= 0 || param->mData < elem->mNumParams, 8, return -1);
            index = elem->GetParams()[param->mData];
            if (!(index >= 0 && index < object->GetNumRoutingSlots())) {
                TREE_CHECK(this, false, 0x25, return -1);
            }
            slot = object->GetRoutingSlot(index);
        } else if (param->mType == 1) {
            index = param->mData;
            if (!(index >= 0 && index < object->GetNumRoutingSlots())) {
                TREE_CHECK(this, false, 0x25, return -1);
            }
            slot = object->GetRoutingSlot(index);
        } else {
            if (param->mType != 2) {
                TREE_CHECK(this, false, 0x25, return -1);
            }
            index = param->mData;
            if (!(index >= 0 && index < mModule->GetNumGlobalRoutingSlots())) {
                TREE_CHECK(this, false, 0x25, return -1);
            }
            slot = mModule->GetGlobalRoutingSlot(index);
        }
        slot->SetAllowFailureTrees(param->GetAllowFailureTrees());
        return GotoRoutingSlot(object, slot, (int &)elem->mWaiting);
    }
    return GotoRoutingSlot(object, 0, (int &)elem->mWaiting);
}

int cXPerson::IsIdle()
{
    return field_0x538 ^ 1;
}

int cXPerson::IsModelLoaded()
{
    ESim *sim = (ESim *)mESimPerson;
    if (sim && sim->mModelLoaded)
        return 1;
    return 0;
}

// Primitive 0x1d on a Sim: influence goes to cXObject's version, and the rest is the Sim's own list.
long cXPerson::TrySetMotiveDelta(StackElem *elem, XPrimParam *primParam)
{
    SetMotiveDeltaParam *param = (SetMotiveDeltaParam *)primParam;
    if (param->IsInfluence())
        return cXObject::TrySetMotiveDelta(elem, primParam);
    if (param->GetClearAll()) {
        mMotiveIncs.clear();
        return 1;
    }
    switch (param->mMotive) {
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 12:
    case 14:
    case 15:
        break;
    default:
        TREE_ERROR(0x1a);
        return -1;
    }
    s16 delta;
    s16 limit;
    if (InterpValue(param->mDeltaScope, param->mDeltaData, 0, 0, &delta, 0) == -1)
        return -1;
    if (InterpValue(param->mLimitScope, param->mLimitData, 0, 0, &limit, 0) == -1)
        return -1;
    if (mMotiveIncs.size() < 0x10) {
        MotiveInc inc;
        inc.mMotive = param->mMotive;
        inc.mDelta = delta * 0.00055555562f;
        inc.mLimit = limit;
        mMotiveIncs.push_back(inc);
    }
    return 1;
}

// Primitive 0x1b: go to a place around the stack object.
class GotoRelativeParam {
public:
    u16 pad_0x0;
    s8 mLocation;  // 0x02
    s8 mDirection; // 0x03
    u16 pad_0x4;
    u8 mFlags;     // 0x06  bit 1 no failure trees, 2 allow different levels

    bool GetAllowFailureTrees() const { return ((mFlags >> 1) ^ 1) & 1; }
    bool GetAllowDifferentAlts() const { return (mFlags >> 2) & 1; }
};

long cXPerson::TryGotoRelative(StackElem *elem, XPrimParam *primParam)
{
    GotoRelativeParam *param = (GotoRelativeParam *)primParam;
    if (!IsModelLoaded())
        return 2;
    cXObject *object = GetObjectFromID(elem->mStackObject);
    if (elem->mWaiting) {
        ((SAnimator2 *)mAnimator)->EnableSmoothRoute();
        return GotoRoutingSlot(object, 0, (int &)elem->mWaiting);
    }
    RoutingSlot slot;
    slot.mMultiplier[0] = 1;
    slot.SetTileDistances(1.0f, 1.0f, 1.0f);
    slot.SetAllowFailureTrees(param->GetAllowFailureTrees());
    slot.SetAllowDifferentAlts(param->GetAllowDifferentAlts());
    switch (param->mLocation) {
    case -2:
        slot.SetIsOnTopOfObject();
        break;
    case -1:
        slot.AllowDirection(0);
        slot.AllowDirection(2);
        slot.AllowDirection(4);
        slot.AllowDirection(6);
        slot.SetTileDistances(1.0f, 2.0f, 1.0f);
        break;
    case 0:
    case 2:
    case 4:
    case 6:
        slot.AllowDirection(param->mLocation);
        break;
    case 1:
        slot.AllowDirection(0);
        slot.AllowDirection(2);
        break;
    case 3:
        slot.AllowDirection(2);
        slot.AllowDirection(4);
        break;
    case 5:
        slot.AllowDirection(4);
        slot.AllowDirection(6);
        break;
    case 7:
        slot.AllowDirection(6);
        slot.AllowDirection(0);
        break;
    default:
        slot.AllowDirection(0);
        slot.AllowDirection(2);
        slot.AllowDirection(4);
        slot.AllowDirection(6);
        slot.SetTileDistances(1.0f, 2.0f, 1.0f);
        break;
    }
    switch (param->mDirection) {
    case -2:
        slot.mFacing = -2;
        break;
    case -1:
        slot.mFacing = -3;
        break;
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        slot.SetFacingDirection(param->mDirection);
        break;
    default:
        return 0;
    }
    return GotoRoutingSlot(object, &slot, (int &)elem->mWaiting);
}

// Primitive 0x11: count a parameter down, and watch for an interruption.
struct IdleForInputParam {
    s16 mParam; // 0x00
    s16 mAllow; // 0x02
};

long cXPerson::TryIdleForInput(StackElem *elem, XPrimParam *primParam)
{
    IdleForInputParam *param = (IdleForInputParam *)primParam;
    int interrupt = ShouldInterrupt();
    TREE_CHECK(this, param->mParam >= 0 && param->mParam < elem->mNumParams, 8, return -1);
    s16 *counter = &elem->GetParams()[param->mParam];
    if (!interrupt) {
        if (*counter == 0) {
            s16 flags = mVars[8];
            mVars.WriteVar(8, flags & ~0x40);
            return 1;
        }
        --*counter;
        return 2;
    }
    return executeInterruptOnIdlePrimitve(elem, counter, param->mAllow != 0);
}

// Wii: GetShaderForObject. Returns the icon, and the shader through the pointer.
u32 GetShaderForObject(cXObject *object, ERShader **shader);

// Wii: ActionQueue::Insert, which calls Queue<Interaction, 12>::Insert and AddActionToHUD. PS2
// inlines both, and Interaction::GetID.
int ActionQueue::Insert(const Interaction &action, u32 index)
{
    if (!QueueInsert(action, index))
        return 0;
    if (At(index)->field_0x30 == 0)
        At(index)->SetUniqueID();

    GameData *gd = &_gd;
    if (gd->mHud)
        mHudOff = 0;
    if (mHudOff)
        return 1;
    Interaction *queued = At(index);
    if (!IsVisibleAction(*queued))
        return 1;
    ERShader *shader;
    u32 icon = GetShaderForObject(queued->GetIconObject(), &shader);
    if (!icon && !shader)
        return 1;
    u32 guid = FindVisualInsertGUID(index);
    if (gd->mHud)
        gd->mHud->AddAction(queued, queued->GetName(), icon, shader, guid);
    if (shader)
        shader->DelRef();
    return 1;
}

inline void ActionQueue::RemoveActionFromHUD(int index)
{
    if (mHudOff)
        return;
    if (index >= (int)Count())
        return;
    Interaction *queued = At(index);
    if (_gd.mHud)
        _gd.mHud->RemoveAction(queued);
}

// The tail of Insert above, which PS2 inlines there too.
inline void ActionQueue::AddActionToHUD(int index)
{
    GameData *gd = &_gd;
    if (gd->mHud)
        mHudOff = 0;
    if (mHudOff)
        return;
    Interaction *queued = At(index);
    if (!IsVisibleAction(*queued))
        return;
    ERShader *shader;
    u32 icon = GetShaderForObject(queued->GetIconObject(), &shader);
    if (!icon && !shader)
        return;
    u32 guid = FindVisualInsertGUID(index);
    if (gd->mHud)
        gd->mHud->AddAction(queued, queued->GetName(), icon, shader, guid);
    if (shader)
        shader->DelRef();
}

int ActionQueue::SetIconObject(cXObject *object, u32 index)
{
    if (index >= Count())
        return 0;
    Interaction *action = At(index);
    if (action->GetIconObject() != object) {
        action->SetIconObjectOutOfLine(object);
        if (!IsVisibleAction(*action))
            RemoveActionFromHUD(index);
        else
            AddActionToHUD(index);
    }
    return 1;
}

#ifdef NON_MATCHING
// 16 of 141 words differ, all from one test in the inlined IsVisibleAction: for "not hidden" the game sets
// 1 and clears it with movn, ours flips the bit with xori, as the game does in every other copy of
// this inline; the register numbers follow from that. Tried: the flag set and cleared in an if, an else, a ?:, a
// switch, a loop, a do/while (0) and helpers returning int and bool, the hidden bit in a local, and the
// caller with the answer in a local, either way round and with the action by pointer and reference.
// Puts the action on the HUD, or takes it off when it isn't shown. False when nothing is at the index.
bool ActionQueue::UpdateAction(u32 index)
{
    if (index >= Count())
        return false;
    if (!IsVisibleInline(*At(index)))
        RemoveActionFromHUD(index);
    else
        AddActionToHUD(index);
    return true;
}
#endif

// Wii's name. Takes an action out. When the one that then comes first carries on from a visible one,
// it is shown in its place.
bool ActionQueue::Remove(u32 index)
{
    if (index >= Count())
        return false;
    RemoveActionFromHUD(index);
    int visible = IsVisibleInline(*At(index));
    if (!QueueRemove(index, 1))
        return false;
    if (index == 0 && Count() && At(0)->GetContinuation() && visible) {
        At(0)->SetHidden(false);
        AddActionToHUD(0);
    }
    return true;
}

extern Interaction *sImmediateAction;
extern cXPerson *sImmediatePerson;

// An immediate action runs its tree to the end at once, at its own priority, if its test
// passes and no other immediate action is running. A tree that leaves priority -100 clears it.
int cXPerson::RunImmediateAction(Interaction *action)
{
    cXObject *object = action->GetStackObjectOutOfLine();
    ObjTestSim test(this, object);
    test.TestInteraction(action, false, true, true, 0);
    if (!action->GetAvailable())
        return 0;
    if (sImmediateAction)
        return 0;
    sImmediateAction = action;
    sImmediatePerson = this;
    s16 priority = GetPersonData(0xe);
    SetPersonData(0xe, action->GetPriority());
    RunOneTickTree(object->mSelector->mBehavior, object->GetID(), action->field_0x38, action->field_0x18);
    sImmediateAction = 0;
    sImmediatePerson = 0;
    if (GetPersonData(0xe) == -100)
        SetPersonData(0xe, 0);
    else
        SetPersonData(0xe, priority);
    if (!action->HasID())
        action->SetUniqueID();
    return 1;
}

int cXPerson::AddAction(Interaction *action)
{
    TreeTableEntry *entry = action->GetEntry();
    if (!entry)
        return 0;
    if (entry->GetImmediate())
        return RunImmediateAction(action);

    if (!entry->GetAllowConsecutive() && mActionQueue.Count()) {
        Interaction *last = mActionQueue.At(mActionQueue.Count() - 1);
        if (last->GetIconObject() == action->GetIconObject()
            && last->mTreeTabIndex == action->mTreeTabIndex)
            return 0;
    }

    int priority = action->GetPriority();
    action->SetUniqueID();
    int toFront = 0;
    if (action->GetContinuation() || action->GetPushToHead() || action->GetRunAsSub())
        toFront = 1;
    if (action->GetContinuation() && action->GetCarryNameOver())
        action->SetName(GetCurrentAction()->GetName());

    int visible = mActionQueue.CountVisible();
    if (visible >= 8) {
        int full = 1;
        if (!toFront) {
            int lower = 0;
            u32 i = 0;
            if (field_0x538 != 0)
                i = 1;
            for (; i < mActionQueue.Count(); i++) {
                Interaction *queued = mActionQueue.At(i);
                if ((int)queued->field_0x28 < priority && !queued->GetMustRun()
                    && mActionQueue.IsVisibleInline(*queued))
                    lower++;
            }
            if (visible - lower <= 7)
                full = 0;
        }
        if (full) {
            if (!action->GetMustRun())
                return 0;
            action->mFlags |= 0x10;
        }
    }

    if (action->GetRunAsSub())
        return mActionQueue.Insert(*action, 0);
    if (toFront)
        return mActionQueue.Insert(*action, GetPendingAction());

    for (u32 i = GetPendingAction(); i < mActionQueue.Count();) {
        Interaction *queued = mActionQueue.At(i);
        if ((int)queued->field_0x28 < priority && !queued->GetMustRun())
            ActionSkipped(*queued);
        else
            i++;
    }

    if (sImmediateAction && this == sImmediatePerson) {
        if (action->GetCarryNameOver())
            action->SetName(sImmediateAction->GetName());
        *sImmediateAction = *action;
    }
    return mActionQueue.Insert(*action, mActionQueue.Count());
}

void RoutingSlot::WriteSlot(SlotDescriptor *descriptor) const
{
    descriptor->mType = 3;
    descriptor->mFlags = mFlags;
    descriptor->mMultiplier[0] = mMultiplier[0];
    descriptor->mMultiplier[1] = mMultiplier[1];
    descriptor->mMultiplier[2] = mMultiplier[2];
    descriptor->mSnapTarget = mSnapTarget;
    descriptor->mMin = mMin;
    descriptor->mMax = mMax;
    descriptor->mOptimal = mOptimal;
    descriptor->mGradient = mGradient;
    descriptor->mFacing = mFacing;
    descriptor->mResolution = mResolution;
    descriptor->mOffset[0] = mOffsetX;
    descriptor->mOffset[1] = mOffsetY;
    descriptor->mOffset[2] = mOffsetZ;
}

void RoutingSlot::SetDistances(int min, int max, int optimal)
{
    mMin = min;
    mMax = max;
    mOptimal = optimal;
}

f32 RoutingSlot::GetXOffset(int simType) const
{
    f32 extra;
    if (mFacing <= 0 || mFacing == 4)
        return mOffsetX;
    if ((mFacing & 1) == 0) {
        if (mFacing == 2)
            extra = -kStraightOffset[simType];
        else
            extra = kStraightOffset[simType];
    } else if (mFacing == 1 || mFacing == 3) {
        extra = -kCornerOffset[simType];
    } else {
        extra = kCornerOffset[simType];
    }
    return mOffsetX + extra;
}

f32 RoutingSlot::GetYOffset(int simType) const
{
    f32 extra;
    if (mFacing < 0 || mFacing == 2 || mFacing == 6)
        return mOffsetY;
    if ((mFacing & 1) == 0) {
        if (mFacing == 4)
            extra = -kStraightOffset[simType];
        else
            extra = kStraightOffset[simType];
    } else if (mFacing == 3 || mFacing == 5) {
        extra = -kCornerOffset[simType];
    } else {
        extra = kCornerOffset[simType];
    }
    return mOffsetY + extra;
}

void RoutingSlot::AllowDirection(int direction)
{
    if ((u32)direction < 8)
        mFlags |= 1 << direction;
}

void RoutingSlot::SetFacingDirection(int direction)
{
    if ((u32)direction < 8)
        mFacing = direction;
}

void RoutingSlot::SetTileDistances(f32 min, f32 max, f32 preferred)
{
    mMin = (int)(min * 16.0f);
    mMax = (int)(max * 16.0f);
    mOptimal = (int)(preferred * 16.0f);
}

RoutingSlot::RoutingSlot()
{
    mOffsetX = 0;
    mOffsetY = 0;
    mOffsetZ = 0;
    mFlags = 0;
    mMultiplier[0] = 0;
    mMultiplier[1] = 0;
    mMultiplier[2] = 0;
    mSnapTarget = -1;
    mMin = 16;
    mMax = 16;
    mOptimal = 16;
    mGradient = 0.1875f;
    mFacing = -2;
    mResolution = 16;
}

#include "game/simulator/core2/cXPortal.h"

// cXObject.cpp's body: an inline has to be defined in each unit that inlines it.
inline int cXObject::GetTreeID(ObjEntryPoint entry)
{
    return mSelector->GetFnTable()->HasFunction(entry);
}

// Wii: TryRoomRouting. A route to another room goes through a portal: the best one runs its
// portal tree with the Sim and becomes the route's current portal.
int cXPerson::TryRoomRouting(XRoute *route)
{
    if (route->mCurPortal == 0 && !cXPortal::InitPortalRoute(mModule, this, route->mDest))
        return 0;
    cXPortal *portal = cXPortal::FindBestPortal(mModule, this, route->mDest);
    if (portal == 0)
        return 0;
    s16 tree = portal->GetTreeID(kObjEntryPortal);
    if (tree == 0 || !GosubObjectTree(portal, 0, tree, false))
        return 0;
    cXPortal::BeginningPortalTree(mModule, this, portal);
    route->mCurPortal = portal;
    return 1;
}

// Through a portal: done once the Sim is in the destination's room, else route again.
cXPerson::RoutingState cXPerson::Routing_WaitingForPortal(bool &done, TreeReturnCode &code)
{
    XRoute *route = GetCurrentRoute();
    if (ShouldInterrupt() && mAnimator->IsInterruptable()) {
        route->mResult = 4;
        return kRoutingFailed;
    }
    s16 destRoom = route->mDest->mVars[0x1d];
    if (destRoom != mVars[0x1d]) {
        cXPortal *portal = route->mCurPortal;
        if (portal && !GetLastResult())
            cXPortal::FailedPortalTree(mModule, this, portal);
        if (TryRoomRouting(route)) {
            SetPersonData(0x20, 0);
            code = 3;
            done = true;
            return kRoutingWaitingForPortal;
        }
        route->mResult = 2;
        return kRoutingNeedFailureFeedback;
    }
    SetPersonData(0x20, route->field_0x9c);
    return kRoutingInitial;
}

// One step of the walk. The animator's answer is also the tree's code.
cXPerson::RoutingState cXPerson::Routing_Walking(bool &done, TreeReturnCode &code)
{
    XRoute *route = GetCurrentRoute();
    if (ShouldInterrupt() && mAnimator->IsInterruptable()) {
        route->mResult = 4;
        return kRoutingWalkTerminated;
    }
    if (mRoutes.size() == 0)
        return kRoutingWalkTerminated;
    if (mPath.size() == 0)
        return kRoutingWalkTerminated;
    code = mAnimator->FollowOneStep();
    switch (code) {
    case 2:
        done = true;
        return kRoutingWalking;
    case 1:
        return kRoutingWalkingSucceeded;
    case 0:
        return kRoutingWalkingFailed;
    }
    return kRoutingWalkingFailed;
}

// For up to 30 ticks the Sim plays its "sg_route waiting animation" tree, then routes again.
cXPerson::RoutingState cXPerson::Routing_Waiting(bool &done, TreeReturnCode &code)
{
    XRoute *route = GetCurrentRoute();
    if (ShouldInterrupt() && mAnimator->IsInterruptable()) {
        route->mResult = 4;
        return kRoutingFailed;
    }
    int start = route->mWaitStartTicks;
    if (!start)
        start = GetSimulator()->mTicks;
    if (GetSimulator()->mTicks - start < 30) {
        s16 tree = mSelector->mBehavior->GetTreeIDByName("sg_route waiting animation");
        if (tree && GosubObjectTree(this, 0, tree, false)) {
            code = 3;
            done = true;
            return kRoutingWaiting;
        }
    }
    route->mWaitStartTicks = 0;
    mAnimator->field_0x664 = 0;
    return kRoutingInitial;
}

// The route failed. If the slot allows it, the target's "gl_route failure feedback" tree runs
// with the result and the blocking object as its parameters.
cXPerson::RoutingState cXPerson::Routing_NeedFailureFeedback(bool &done, TreeReturnCode &code)
{
    XRoute *route = GetCurrentRoute();
    if (route->mResult == 0)
        route->mResult = 1;
    SetPersonData(0x1c, route->mResult);
    if ((route->GetRoutingSlot()->mFlags >> 14) & 1) {
        s16 tree = route->mDest->mSelector->mBehavior->GetTreeIDByName("gl_route failure feedback");
        s16 params[4] = {route->GetResult(), route->mBlockingObjectID, 0, 0};
        if (tree && GosubObjectTree(route->mDest, params, tree, false)) {
            SetPersonData(0x20, 0);
            code = 3;
            done = true;
            return kRoutingWaitingForFailureFeedback;
        }
    } else if (!mAnimator->EndFollow()) {
        done = true;
    }
    mAnimator->field_0x664 = 0;
    return kRoutingFailed;
}

// Standing up: back to the start once the Sim is idle, else failure feedback with result 6.
cXPerson::RoutingState cXPerson::Routing_WaitingForStand(bool &done, TreeReturnCode &code)
{
    XRoute *route = GetCurrentRoute();
    SetPersonData(0x20, route->field_0x9c);
    int transition = GetLastTransition();
    if (transition && IsIdling())
        return kRoutingInitial;
    route->mResult = 6;
    return kRoutingNeedFailureFeedback;
}

// Waits for a routing turn, then plans the route: InitRoute's answer is the tree's code.
cXPerson::RoutingState cXPerson::Routing_FoundGoals(bool &done, TreeReturnCode &code)
{
    if (!CanRouteThisFrame()) {
        if (!mInRoutingQueue) {
            s_RoutingQueue.Enqueue(this);
            mInRoutingQueue = 1;
        }
        code = 2;
        done = true;
        return kRoutingFoundGoals;
    }
    s_nNumRoutedThisFrame++;
    code = InitRoute(GetCurrentRoute());
    PopFromRoutingQueue(this);
    switch (code) {
    case 2:
        return kRoutingFoundPath;
    case 3:
        SetPersonData(0x20, 0);
        done = true;
        return kRoutingWaitingForSit;
    case 0:
        return kRoutingTrapped;
    case 1:
        return kRoutingSucceeded;
    }
    return kRoutingFailed;
}

// Another Sim was asked to move. The Sim first plays "sg_route ask to move animation" at it, then
// "sg_route waiting animation" for up to 300 ticks, and is trapped if the other doesn't move.
cXPerson::RoutingState cXPerson::Routing_WaitingForPersonToMove(bool &done, TreeReturnCode &code)
{
    XRoute *route = GetCurrentRoute();
    if (ShouldInterrupt() && mAnimator->IsInterruptable()) {
        route->mResult = 4;
        return kRoutingFailed;
    }
    mAnimator->field_0x664 = 0;
    if (route->mMovingPerson == 0) {
        route->mWaitStartTicks = 0;
        if (route->mMoveSuccess)
            route->mTrapCount = 0;
        return kRoutingInitial;
    }
    if (route->mWaitStartTicks == 0) {
        s16 tree = mSelector->mBehavior->GetTreeIDByName("sg_route ask to move animation");
        if (tree && GosubObjectTree(this, 0, tree, false)) {
            GetCurElem()->mStackObject = route->mMovingPerson->mID;
            code = 3;
            done = true;
            route->mWaitStartTicks = GetSimulator()->mTicks;
            return kRoutingWaitingForPersonToMove;
        }
        return kRoutingTrapped;
    }
    if (GetSimulator()->mTicks - route->mWaitStartTicks < 300) {
        s16 tree = mSelector->mBehavior->GetTreeIDByName("sg_route waiting animation");
        if (tree && GosubObjectTree(this, 0, tree, false)) {
            code = 3;
            done = true;
            return kRoutingWaitingForPersonToMove;
        }
    }
    route->mWaitStartTicks = 0;
    return kRoutingTrapped;
}

// Trapped: on the routing turn, the trap count steps 0 to 3. A Sim that has moved more than 8
// sixteenths of a tile since last time routes again; then it asks others to move; then it
// routes again; then failure feedback.
cXPerson::RoutingState cXPerson::Routing_Trapped(bool &done, TreeReturnCode &code)
{
    if (!CanRouteThisFrame()) {
        if (!mInRoutingQueue) {
            s_RoutingQueue.Enqueue(this);
            mInRoutingQueue = 1;
        }
        code = 2;
        done = true;
        return kRoutingTrapped;
    }
    s_nNumRoutedThisFrame++;
    PopFromRoutingQueue(this);
    code = 2;
    mAnimator->field_0x664 = 0;
    XRoute *route = GetCurrentRoute();
    if (route->mTrapCount == 0) {
        FTilePt last = route->mLastLocation;
        int dist = last.SquareDist(GetLocationRef());
        last = GetLocationRef();
        route->mLastLocation = last;
        if (dist > 0x40) {
            route->mTrapCount = 0;
            return kRoutingInitial;
        }
        route->mTrapCount = 1;
        return kRoutingTrapped;
    }
    if (route->mTrapCount == 1) {
        route->mTrapCount = 2;
        if (!route->mMovingPerson && AskOthersToMove(route))
            return kRoutingWaitingForPersonToMove;
        return kRoutingNeedFailureFeedback;
    }
    if (route->mTrapCount == 2) {
        route->mTrapCount = 3;
        return kRoutingInitial;
    }
    if (route->mTrapCount == 3)
        return kRoutingNeedFailureFeedback;
    return kRoutingFailed;
}

// Arrived: the Sim is placed where it stands, and faces along the last step of the path unless
// variable 9 is set. Person data 0x20 goes to 0x21 if the place works. A Sim that can't be
// placed still succeeds unless it's idle (person data 0 is 0).
cXPerson::RoutingState cXPerson::Routing_Succeeded(bool &done, TreeReturnCode &code)
{
    XRoute *route = GetCurrentRoute();
    int placed;
    if (mPersonData[0x20]) {
        SetPersonData(0x21, mPersonData[0x20]);
        placed = CanPlace(GetLocationRef(), mLevel, 0, 0);
        if (!placed)
            SetPersonData(0x21, 0);
    } else {
        placed = CanPlace(GetLocationRef(), mLevel, 0, 0);
    }
    if (placed) {
        Place(GetLocationRef(), mLevel, 0, 0);
        if (mPath.size() >= 2 && mVars[9] == 0) {
            FTilePt from = mPath[mPath.size() - 2];
            s16 dir = from.GetApproximateDirection(mPath[mPath.size() - 1]);
            mVars.WriteVar(1, dir);
            ForceLocation();
        }
        route->mResult = 0;
        code = 1;
        done = true;
    } else {
        if (mPersonData[0] == 0) {
            route->mResult = 1;
            done = false;
            return kRoutingFailed;
        }
        route->mResult = 0;
        done = true;
        code = 1;
    }
    CleanUpAfterFinishingRoute(kRoutingSucceeded);
    return kRoutingSucceeded;
}

// The start of a route. A Sim in another room waits for a portal, unless the target is a portal
// one of its routes already uses. A seated Sim stands up first through its chair's entry point
// 0x1B, with the route's exit direction; seated on something that isn't a chair is error 0x35.
cXPerson::RoutingState cXPerson::Routing_Initial(bool &done, TreeReturnCode &code)
{
    s16 flags = mVars[8];
    if (!(flags & 8))
        return kRoutingFailed;
    XRoute *route = GetCurrentRoute();
    cXObject *dest = route->mDest;
    if (!IsGhost()) {
        s16 destRoom = dest->mVars[0x1d];
        if (destRoom != mVars[0x1d]) {
            if (dest->GetType() == 8) {
                for (XRoute *other = mRoutes.begin(); other != mRoutes.end(); ++other) {
                    if ((cXObject *)other->mCurPortal == dest)
                        return kRoutingFailed;
                }
            }
            return kRoutingWaitingForPortal;
        }
    }
    if (ShouldInterrupt() && mAnimator->IsInterruptable()) {
        route->mResult = 4;
        return kRoutingFailed;
    }
    route->BuildGoalList();
    if (mPersonData[0] == 1) {
        if (route->IsPersonSittingOnChairGoal(this))
            return kRoutingSucceeded;
        cXObject *chair = GetContainer();
        if (chair && chair->mSelector->GetFnTable()->HasFunction(0x1a)) {
            s16 tree = chair->mSelector->GetFnTable()->HasFunction(0x1b);
            if (tree) {
                s16 params[4] = {route->GetExitDirFlag()};
                if (GosubObjectTree(chair, params, tree, false)) {
                    SetPersonData(0x12, route->GetExitDirFlag());
                    SetPersonData(0x20, 0);
                    code = 3;
                    done = true;
                    return kRoutingWaitingForStand;
                }
            }
        } else {
            TREE_ERROR(0x35);
            code = -1;
            done = true;
        }
        return kRoutingFailed;
    }
    done = true;
    return kRoutingFoundGoals;
}

#include "game/simulator/core/cXMTObject.h"

// The routing state machine. State 0 or 0x15 starts a route to the slot; then the handler for
// each state runs until one says it is done this tick. The tree's code comes back.
long cXPerson::GotoRoutingSlot(cXObject *object, const RoutingSlot *slot, int &state)
{
    if (state == 0 || state == 0x15) {
        // A TS2 slot on a multi-tile object goes to the first part that has one.
        if (slot && slot->IsTS2RoutingSlot() && object->IsMultiTile()) {
            cXMTObject *part = object->GetMTObject();
            while (part) {
                if (part->mDef && part->mDef[0x1d] > 0) {
                    object = part;
                    part = 0;
                } else {
                    part = part->mNextPart;
                }
            }
        }
        bool gone = false;
        if (!object || !object->IsInWorldOutOfLine())
            gone = true;
        if (gone) {
            if (object)
                object->IsPortal();
            return 0;
        }
        XRoute route(this, object, slot);
        if (IsGhost())
            route.GetRoutingSlot()->mFlags |= 0x800;
        if (mRoutes.size() && !mRoutes[0].GetRoutingSlot()->GetAllowFailureTrees()) {
            route.GetRoutingSlot()->SetAllowFailureTrees(false);
        } else if (mRoutes.size() == 0 && mVars[0x11] == 0 && route.mDest == route.mStart
                   && route.GetRoutingSlot()->mFacing == -2) {
            CalcShortDistance(route.mDest);
            return 1;
        }
        if (mRoutes.size() == 0)
            mAnimator->field_0x664 = 0;
        mRoutes.push_back(route);
        state = kRoutingInitial;
    }

    XRoute *route = GetCurrentRoute();
    if (!route)
        return 0;
    if (!route->mDest) {
        mAnimator->IsFollowing();
        state = 0;
        mRoutes.pop_back();
        return 2;
    }
    bool gone = false;
    if (!route->mDest || !route->mDest->IsInWorldOutOfLine())
        gone = true;
    if (gone) {
        if (state == kRoutingWalking)
            state = kRoutingObjectDeletedWhileWalking;
        else
            state = kRoutingObjectDeleted;
    }
    if (!route->mValid) {
        // States 4 to 0x11 change nothing. They are in two runs so that GCC still builds the
        // jump table the game has (a single run of identical cases turns it into tests).
        switch (state) {
        case kRoutingWaitingForSit:
        case kRoutingWaitingForStand:
        case kRoutingTrapped:
        case kRoutingFailed:
        case kRoutingSucceeded:
        case kRoutingWalkingSucceeded:
        case kRoutingWalkingFailed:
            break;
        case kRoutingWaitingForPortal:
            route->mCurPortal = 0;
            break;
        case kRoutingWalking:
            state = kRoutingRouteInvalidatedWhileWalking;
        case kRoutingWalkTerminated:
        case kRoutingFoundPath:
        case kRoutingWaiting:
        case kRoutingWaitingForPersonToMove:
        case kRoutingRouteInvalidatedWhileWalking:
        case kRoutingNeedFailureFeedback:
        case kRoutingWaitingForFailureFeedback:
            ;
        }
        route->mValid = 1;
    }

    bool done = false;
    TreeReturnCode code = 2;
    do {
        switch (state) {
        case 0:
            break;
        case kRoutingFailed:
            state = Routing_Failed(done, code);
            break;
        case kRoutingSucceeded:
            state = Routing_Succeeded(done, code);
            break;
        case kRoutingNeedFailureFeedback:
            state = Routing_NeedFailureFeedback(done, code);
            break;
        case kRoutingWaitingForFailureFeedback:
            state = Routing_WaitingForFailureFeedback(done, code);
            break;
        case kRoutingWaitingForPortal:
            state = Routing_WaitingForPortal(done, code);
            break;
        case kRoutingTrapped:
            state = Routing_Trapped(done, code);
            break;
        case kRoutingInitial:
            state = Routing_Initial(done, code);
            break;
        case kRoutingFoundGoals:
            state = Routing_FoundGoals(done, code);
            break;
        case kRoutingFoundPath:
            state = Routing_FoundPath(done, code);
            break;
        case kRoutingWalking:
            state = Routing_Walking(done, code);
            break;
        case kRoutingObjectDeleted:
            state = Routing_ObjectDeleted(done, code);
            break;
        case kRoutingObjectDeletedWhileWalking:
            state = Routing_ObjectDeletedWhileWalking(done, code);
            break;
        case kRoutingWalkingFailed:
            state = Routing_WalkingFailed(done, code);
            break;
        case kRoutingRouteInvalidatedWhileWalking:
            state = Routing_RouteInvalidatedWhileWalking(done, code);
            break;
        case kRoutingWalkTerminated:
            state = Routing_WalkTerminated(done, code);
            break;
        case kRoutingWalkingSucceeded:
            state = Routing_WalkingSucceeded(done, code);
            break;
        case kRoutingWaitingForSit:
            state = Routing_WaitingForSit(done, code);
            break;
        case kRoutingWaitingForStand:
            state = Routing_WaitingForStand(done, code);
            break;
        case kRoutingWaitingForPersonToMove:
            state = Routing_WaitingForPersonToMove(done, code);
            break;
        case kRoutingWaiting:
            state = Routing_Waiting(done, code);
            break;
        default:
            state = kRoutingFailed;
            break;
        }
    } while (!done);
    if (code != 2)
        mIgnoredObject = 0;
    return code;
}

// A failed route keeps its result, or gets 1, and the tree goes on with code 0.
cXPerson::RoutingState cXPerson::Routing_Failed(bool &done, TreeReturnCode &code)
{
    XRoute *route = GetCurrentRoute();
    if (route->mResult == 0)
        route->mResult = 1;
    CleanUpAfterFinishingRoute(kRoutingFailed);
    code = 0;
    done = true;
    return kRoutingFailed;
}

// Sitting down: succeeded, or failure feedback with person data 0x1C as the result (5 if 0).
cXPerson::RoutingState cXPerson::Routing_WaitingForSit(bool &done, TreeReturnCode &code)
{
    XRoute *route = GetCurrentRoute();
    if (GetLastTransition())
        return kRoutingSucceeded;
    s16 result = mPersonData[0x1c];
    if (result == 0)
        route->mResult = 5;
    else
        route->mResult = result;
    return kRoutingNeedFailureFeedback;
}

// The next four wait for the animator to finish the walk, then move on.
cXPerson::RoutingState cXPerson::Routing_WalkingSucceeded(bool &done, TreeReturnCode &code)
{
    if (mAnimator->EndFollow())
        return kRoutingSucceeded;
    done = true;
    return kRoutingWalkingSucceeded;
}

cXPerson::RoutingState cXPerson::Routing_WalkingFailed(bool &done, TreeReturnCode &code)
{
    if (mAnimator->EndFollow())
        return kRoutingTrapped;
    done = true;
    return kRoutingWalkingFailed;
}

cXPerson::RoutingState cXPerson::Routing_WalkTerminated(bool &done, TreeReturnCode &code)
{
    if (mAnimator->EndFollow())
        return kRoutingFailed;
    done = true;
    return kRoutingWalkTerminated;
}

// A path was found: the animator starts following it, with the distance to the target.
cXPerson::RoutingState cXPerson::Routing_FoundPath(bool &done, TreeReturnCode &code)
{
    XRoute *route = GetCurrentRoute();
    f32 distance = CalcShortDistance(route->mDest);
    mAnimator->BeginFollow(distance);
    done = true;
    return kRoutingWalking;
}

cXPerson::RoutingState cXPerson::Routing_RouteInvalidatedWhileWalking(bool &done, TreeReturnCode &code)
{
    if (mAnimator->EndFollow())
        return kRoutingInitial;
    done = true;
    return kRoutingRouteInvalidatedWhileWalking;
}

cXPerson::RoutingState cXPerson::Routing_WaitingForFailureFeedback(bool &done, TreeReturnCode &code)
{
    XRoute *route = GetCurrentRoute();
    SetPersonData(0x1c, route->mResult);
    mAnimator->field_0x664 = 0;
    return kRoutingFailed;
}

cXPerson::RoutingState cXPerson::Routing_ObjectDeleted(bool &done, TreeReturnCode &code)
{
    mAnimator->field_0x664 = 0;
    return kRoutingFailed;
}

cXPerson::RoutingState cXPerson::Routing_ObjectDeletedWhileWalking(bool &done, TreeReturnCode &code)
{
    if (mAnimator->EndFollow())
        return kRoutingObjectDeleted;
    done = true;
    return kRoutingObjectDeletedWhileWalking;
}

#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/FixedWorld.h"
#include "common/EGlobal.h"

void cXPerson::SetPersonData(int index, s16 value)
{
    mPersonData[index] = value;
}

void cXPerson::SetAwareOfObject(cXObject *object)
{
    mAnimator->SetAwareOfObject(object);
}

void cXPerson::SetAwareOfObjectKilled(cXObject *object)
{
    mAnimator->SetAwareOfObjectKilled(object);
}

void cXPerson::ClearAwareOfObject(cXObject *object)
{
    mAnimator->ClearAwareOfObject(object);
}

// Wii calls the animator's GetNonCostumedSimDescription twice; PS2 inlines it and loads once.
CasSimDescription *cXPerson::GetNonCostumedSimDescription()
{
    if (mAnimator != 0 && mAnimator->mNonCostumedSimDescription != 0)
        return mAnimator->mNonCostumedSimDescription;
    return (CasSimDescription *)GetSimDescription();
}

void cXPerson::SetCurrentActionText(const BString2 &text)
{
    if (mActionQueue.Count() != 0)
        mActionQueue.At(0)->SetName(text);
}

// The object a Sim is being run by: the last record pushed, or the Sim itself.
cXObject *cXPerson::GetControllingObject()
{
    int count = mObjectRecords.size();
    if (count > 0)
        return mObjectRecords[count - 1].mObject;
    return this;
}

void cXPerson::Turn(int a)
{
    cXObject::Turn(a);
    if (mAnimator != 0)
        mAnimator->setAnimationDirectionToPersonDirection();
}

// Person data 0x1D is cleared after the animator snaps to the Sim's position.
void cXPerson::ForceLocation()
{
    mAnimator->ForceLocation();
    SetPersonData(0x1d, 0);
}

// Wii calls cXObject::PreSave first; PS2 doesn't.
void cXPerson::PreSave()
{
    GetNeighborhood()->SavePersistentData(this);
}

// Object types 0x23 to 0x25 (word 5 of the definition) count as DC objects.
bool cXPerson::IsCarryingDCObject()
{
    if (!IsCarrying())
        return false;
    int type = GetObjectFromID(GetObjectSlotOutOfLine(0)->mObjectID)->GetDef()[5];
    bool result = false;
    if (type >= 0x23 && type <= 0x25)
        result = true;
    return result;
}

// Tree 0x189 anywhere on the Sim's stack means the Sim is dying; it also marks the Sim's
// neighbour as a ghost.
bool cXPerson::IsPersonDying()
{
    for (int i = mStack.GetStackSize() - 1; i >= 0; i--) {
        if (mStack.GetNthFrame(i)->GetTreeID() == 0x189) {
            GetNeighbor()->SetIsGhost(true);
            return true;
        }
    }
    return false;
}

// A Sim can be picked up only when EGlobal 0x414 allows anything (the switch UserCanDelete
// also reads). Picking one up first clears bit 0 of variable 1 and turns the animation to the
// Sim's direction.
int cXPerson::UserCanPickup()
{
    if (Globs::pEORGlobals->field_0x414) {
        gPlacementError = 0;
        gPlacementConflict = 0;
        if (mVars[1] & 1) {
            SetData(1, GetData(1) & ~1);
            if (mAnimator != 0)
                mAnimator->setAnimationDirectionToPersonDirection();
        }
        return cXObject::UserCanPickup();
    }
    return 0;
}

#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/objectdata/XObjLang.h"

// Beyond the object armour: while global 2 is set, a Sim whose inventory holds token 0x18
// gets half the damage of type 1 back as armour, or a quarter with token 0x8B instead.
void cXPerson::CalcArmorAgainstDamage(const Weather::DamageEvent &event, Weather::Armor &armor)
{
    cXObject::CalcArmorAgainstDamage(event, armor);
    if (GetSimulator()->GetGlobal(2) != 0) {
        InventoryItems *inventory = InventoryItems::GetInventoryByNeighborID(GetNeighborID());
        if (inventory != 0) {
            if (inventory->GetTokenItemCount(0x18) > 0)
                armor.values[1] += event.amounts[1] / 2;
            else if (inventory->GetTokenItemCount(0x8b) != 0)
                armor.values[1] += event.amounts[1] / 4;
        }
    }
}

void cXPerson::Place(const FTilePt &tile, int level, cXObject *object, int slot)
{
    cXObject::Place(tile, level, object, slot);
    UpdateCurrentRoomInline();
}

// Cancels the last action queued, unless the one before it runs it as a sub-action.
int cXPerson::CancelLastAction()
{
    int count = CountActions(false);
    int subID = -1;
    int id;
    if (count > 0) {
        id = GetIndAction(count - 1, false)->GetID();
        Interaction *action;
        if (count > 1)
            action = GetIndAction(count - 2, false);
        else
            action = GetCurrentAction();
        if (action->GetRunAsSub())
            subID = action->GetID();
    } else {
        id = GetCurrentAction()->GetID();
    }
    int result = 0;
    if (subID == -1)
        result = RemoveAction(id);
    return result;
}

// Person data is cleared except 0xD, 0xF and 0x10, then reloaded from the neighbourhood.
void cXPerson::Reset(bool a)
{
    s16 data15 = GetPersonData(0xf);
    s16 data13 = GetPersonData(0xd);
    s16 data16 = GetPersonData(0x10);
    memset(mPersonData, 0, sizeof(mPersonData));
    SetPersonData(0xf, data15);
    SetPersonData(0xd, data13);
    SetPersonData(0x10, data16);
    GetNeighborhood()->LoadPersistentData(this);
    mAnimator->ResetSuits();
    cXObject::Reset(a);
    mAnimator->Reset();
    field_0x218 = 0;
    mIdleLoopCount = -0x8000;
    ClearIgnoringObject();
    LoadMotiveEffects();
}

// Runs the object's tree as a sub-tree of the Sim's, and remembers the object: variable 0x3E
// of the object counts the Sims running its trees.
int cXPerson::GosubObjectTree(cXObject *object, s16 *params, s16 treeID, bool setIcon)
{
    if (cXObject::GosubObjectTree(object, params, treeID, setIcon)) {
        ObjectRecord record;
        record.mObject = object;
        record.mStackSize = GetStackSize();
        record.mSetIcon = setIcon;
        if (setIcon && field_0x538)
            mActionQueue.SetIconObject(object, 0);
        mObjectRecords.push_back(record);
        object->SetData(0x3e, object->GetData(0x3e) + 1);
        return 1;
    }
    return 0;
}

// NON_MATCHING: 9 of 87 words differ, all register names in the search loop: the game keeps
// the ID in t3 and the divide-by-zero test's zero in t2 (here the other way round), and it tests
// the count in v0 and copies it to a3 where this build computes it straight into a3. The logic is
// complete. Tried (counts for the whole function): a while loop as Wii has it (101, rotated with
// the first iteration copied), for with an unsigned or int index (101), a count local before a
// for (107), a do/while guarded by Count() != 0 (24), the count hoisted into a local (11),
// i declared before action (9, kept), the count declared inside the guard, the ID on the left of
// the compare, the guard as count > 0 and as a second Count() (all 9). Two things it needed: the
// out-of-line constructor and destructor (the inline destructor made it 15 words longer) and
// SetCancelled placed after SetFlag in Interaction (above it, SetFlag became a call).
#ifdef NON_MATCHING
// Takes an action off the queue by its ID. The running one (index 0 while one is pending) is
// only marked cancelled; unless it must run, an idle interaction (0x21, priority 0x32) is
// queued after it when nothing should interrupt. A queued one that must run is marked
// cancelled; anything else is skipped.
int cXPerson::RemoveAction(int id)
{
    u32 i = 0;
    Interaction *action = 0;
    u32 count = mActionQueue.Count();
    if (count != 0) {
        do {
            action = mActionQueue.At(i);
            if (action->GetID() == id)
                break;
            i++;
        } while (i < count);
    }
    if (i == mActionQueue.Count())
        return 0;
    if (i == 0 && field_0x538) {
        action->SetCancelled(true);
        if (!action->GetMustRun()) {
            SetPersonData(0xe, 0);
            if (!ShouldInterrupt()) {
                InteractionStorage storage;
                Interaction *idle = (Interaction *)&storage;
                idle->ConstructOutOfLine(this, this, 0x21, 0x32);
                idle->SetIconObjectOutOfLine(0);
                AddAction(idle);
                idle->DestroyOutOfLine(2);
            }
        }
    } else {
        if (action->GetMustRun()) {
            action->SetCancelled(true);
            return 1;
        }
        ActionSkipped(*action);
    }
    return 1;
}
#endif

void cXPerson::UpdateCurrentRoom()
{
    UpdateCurrentRoomInline();
}

// After a load: a Sim whose selector is the placeholder is cleaned up and killed, and so is a
// ghost after it is hidden. Otherwise the Sim is drawn, unless it is dying.
void cXPerson::PostLoad(int a, Globs::TransitionType type)
{
    GetNeighborhood()->LoadPersistentData(this);
    cXObject::PostLoad(a, type);
    UpdateCurrentRoom();
    mAnimator->ForceLocation();
    if (mSelector == GetObjectFolder()->GetPlaceholder()) {
        mModule->CleanupPeople(this);
        Cleanup(0);
        mModule->AddToKillQueue(mID, true);
    }
    LoadMotiveEffects();
    if (IsGhost()) {
        ((ESim *)mESimPerson)->DrawSim(false);
        mModule->CleanupPeople(this);
        Cleanup(0);
        mModule->AddToKillQueue(mID, true);
    } else if (!IsPersonDying()) {
        mAnimator->SetIdleInitialized(false);
        ((ESim *)mESimPerson)->DrawSim(true);
    } else {
        ((ESim *)mESimPerson)->DrawSim(false);
    }
}

#include "game/cas/CasSimDescription.h"

// Weather damage on a Sim: each type whose armour is under 255 times the scale does its amount
// less the armour (never below zero). Any damage goes to the Sim's description, and the model
// is rebuilt when that reports bit 0 or 1 changed.
void cXPerson::ApplyDamage(const Weather::DamageEvent &event, s16 scale)
{
    if (GetSimDescription() == 0 || mESimPerson == 0)
        return;
    Weather::Armor armor;
    CalcArmorAgainstDamage(event, armor);
    Weather::DamageEvent damage;
    bool damaged = false;
    for (int i = 0; i < 4; i++) {
        if (armor.values[i] < scale * 255) {
            int amount = event.amounts[i] - armor.values[i];
            if (amount < 0)
                amount = 0;
            damage.amounts[i] = amount;
            if (damage.amounts[i] > 0)
                damaged = true;
        } else {
            damage.amounts[i] = 0;
        }
    }
    if (damaged) {
        BitFlags<u32> changed = ((CasSimDescription *)GetSimDescription())->ApplyDamage(GetNeighborID(), damage, 1);
        if (changed[1] || changed[0])
            ((ESim *)mESimPerson)->UpdateSimModel();
    }
}

// Only what SetIdlePlayerSimAutonomous calls; the interactor classes have no header of their own.
namespace InteractorModule {
class DirectInteractor {
public:
    void SetAutonomous(); // 0x1765B8
};
class InteractorManager {
public:
    static InteractorManager *GetSingleton();                    // 0x177FC8
    DirectInteractor *GetPlayerInteractor(int index, int type); // 0x177F18
};
}

// The player's Sim, left idle, is handed to autonomy through its interactor.
void cXPerson::SetIdlePlayerSimAutonomous()
{
    InteractorModule::InteractorManager *manager = InteractorModule::InteractorManager::GetSingleton();
    InteractorModule::DirectInteractor *interactor = 0;
    if (this == _globals.mPlayerPerson)
        interactor = manager->GetPlayerInteractor(0, 0);
    if (interactor != 0)
        interactor->SetAutonomous();
}

// The Sim's primitives; everything else is cXObject's. Opcode 0x26 has a case of its own that
// does nothing, so it returns -1 without reaching cXObject. Animate with behaviour 7 or 8 is
// the object version; any other goes to the Sim's animator.
long cXPerson::TryElement(StackElem *elem, s16 opcode, XPrimParam *param)
{
    long result = -1;
    switch (opcode) {
    case 0x1d:
        result = TrySetMotiveDelta(elem, param);
        break;
    case 6:
        result = TryChangeSuit(elem, param);
        break;
    case 0x1e:
        result = TryGosubFoundAction(elem);
        break;
    case 0x16:
        result = TryLookTowards(elem, param);
        break;
    case 0x2d:
        result = TryGotoRoutingSlot(elem, param);
        break;
    case 3:
        result = TryFindBestAction(elem, param);
        break;
    case 0x11:
        result = TryIdleForInput(elem, param);
        break;
    case 0x40:
        result = TryIdleAnimate(elem, param);
        break;
    case 0x2c: {
        const AnimateNewParam *animate = (const AnimateNewParam *)param;
        int behavior = animate->GetBehavior();
        if (behavior == 7 || behavior == 8)
            result = cXObject::TryAnimate(elem, animate);
        else
            result = mAnimator->TryAnimate(elem, animate);
        break;
    }
    case 0x1b:
        result = TryGotoRelative(elem, param);
        break;
    case 0x25:
        result = TryTestInteractingWith(elem, param);
        break;
    case 0x26:
        break;
    case 0x3e:
        result = TrySocialMode(elem, param);
        break;
    case 0x47:
        result = TryFollowSims(elem, param);
        break;
    default:
        result = cXObject::TryElement(elem, opcode, param);
        break;
    }
    return result;
}

// The Sim's out-of-line inlines, in the game's order (0x1DCA20 to 0x1DD5E0).

// What GetCurrentAction returns with nothing queued; Wii's name. Built elsewhere.
extern Interaction s_emptyCurrentInteraction;

XRoute *cXPerson::GetCurrentRoute()
{
    eastl::vector<XRoute, eastl::allocator> &routes = mRoutes;
    if (routes.empty())
        return 0;
    return routes.mpEnd - 1;
}

f32 cXPerson::GetMotive(int index)
{
    return mMotives.mMotives[index];
}

f32 *cXPerson::GetMotiveRef(int index)
{
    return &mMotives.mMotives[index];
}

// A pending action is left out unless all is set.
Interaction *cXPerson::GetIndAction(int index, bool all)
{
    if (!all && field_0x538)
        index++;
    if (index < 0 || (u32)index >= mActionQueue.Count())
        return 0;
    return mActionQueue.At(index);
}

Interaction *cXPerson::GetCurrentAction()
{
    if (!field_0x538)
        return &s_emptyCurrentInteraction;
    return mActionQueue.At(0);
}

// Primitive 0x25: whether the object in the frame is one whose tree the Sim is running.
long cXPerson::TryTestInteractingWith(StackElem *elem, XPrimParam *param)
{
    s16 id = elem->mStackObject;
    for (ObjectRecord *record = mObjectRecords.begin(); record != mObjectRecords.end(); record++) {
        if (record->mObject->GetID() == id)
            return 1;
    }
    return 0;
}

// The action leaves the queue, and its object runs its queue-skipped tree.
//
// NON_MATCHING: 31 of 42 words, the same length. The game reads the queue's tail inside the
// search loop and keeps tail - head for the bottom test, with the queue's address copied to a2;
// here the tail is read at the bottom. Tried: the loop as written, a reference or pointer to the
// queue, the compare either way round, an if around a do-while (48 words), and a Peek with its
// own bounds check (48 and 55 words).
#ifdef NON_MATCHING
void cXPerson::ActionSkipped(const Interaction &action)
{
    cXObject *object = action.GetStackObjectOutOfLine();
    for (u32 i = 0; i < mActionQueue.Count(); i++) {
        if (&action == mActionQueue.At(i)) {
            mActionQueue.Remove(i);
            break;
        }
    }
    if (object)
        object->RunTree(kObjEntryQueueSkipped, GetID(), 0);
}
#endif

void cXPerson::SetNeighbor(Neighbor *neighbor)
{
    mNeighbor = neighbor;
    GetMotives()->InitDecayRates();
}

// Motive 11 below -30.
bool cXPerson::IsSleeping()
{
    return mMotives.mMotives[11] < -30.0f;
}

int cXPerson::GetSimType()
{
    if (GetNeighbor())
        return GetNeighbor()->GetSimType();
    return 0;
}

bool cXPerson::IsPet()
{
    if (GetNeighbor())
        return GetNeighbor()->IsPet();
    return 0;
}

bool cXPerson::IsBoar()
{
    if (GetSimDescription())
        return 0;
    if (GetServiceNPC()->mType == 5)
        return 1;
    if (GetNeighbor())
        return GetNeighbor()->IsBoar();
    return 0;
}

bool cXPerson::IsDog()
{
    if (GetNeighbor())
        return GetNeighbor()->IsDog();
    return 0;
}

bool cXPerson::IsCat()
{
    if (GetNeighbor())
        return GetNeighbor()->IsCat();
    return 0;
}

// Wii's body here is IsChild, which the Wii's IsChimp calls: a service NPC of type 1.
bool cXPerson::IsChimp()
{
    if (GetSimDescription())
        return 0;
    return GetServiceNPC()->mType == 1;
}

inline bool cXPerson::IsMaleInline()
{
    if (GetSimDescription())
        return ((CasSimDescription *)GetSimDescription())->GetFlag(0);
    return GetServiceNPC()->mGender == 0;
}

// The same test as IsMaleInline, but the gender goes through an int local: written as the
// inline, the service NPC's pointer and its word share one register.
bool cXPerson::IsMale()
{
    if (GetSimDescription())
        return ((CasSimDescription *)GetSimDescription())->GetFlag(0);
    int gender = GetServiceNPC()->mGender;
    return gender == 0;
}

bool cXPerson::IsFemale()
{
    return !IsMaleInline();
}

// Wii asks for the description and ignores it.
bool cXPerson::IsAdult()
{
    return 1;
}

void cXPerson::InvalidateRoutes()
{
    for (XRoute *route = mRoutes.begin(); route != mRoutes.end(); route++)
        route->mValid = 0;
}

// Wii: PopFromRoutingQueue. Only the Sim at the head leaves; it stops counting as queued
// unless it is in the queue again further back.
bool cXPerson::PopFromRoutingQueue(cXPerson *person)
{
    if (!person)
        return false;
    if (IsRoutingQueueEmpty())
        return true;
    if (s_RoutingQueue.Peek(0) == person) {
        s_RoutingQueue.Dequeue(person);
        if (!s_RoutingQueue.Contains(person))
            person->mInRoutingQueue = 0;
        return true;
    }
    return false;
}

// Wii: ShouldInterrupt. Not while person data 0x1F is set; otherwise when the current action
// was cancelled and need not run, a waiting action outranks the Sim's priority (person data
// 0xE) or continues it, motive 5, 7 or 9 is below -99, or the first action runs as a sub.
int cXPerson::ShouldInterrupt()
{
    if (GetPersonData(0x1f) != 0)
        return 0;
    int interrupt = 0;
    if (field_0x538) {
        Interaction *current = mActionQueue.At(0); // GetCurrentAction, inlined
        if (current->GetCancelled() && !current->GetMustRun())
            interrupt = 1;
    }
    if (!interrupt) {
        u32 pending = GetPendingAction();
        if (pending < mActionQueue.Count()) {
            Interaction *next = mActionQueue.At(pending);
            interrupt = 0;
            s16 priority = GetPersonData(0xe);
            if (next->GetPriority() > priority || next->GetContinuation())
                interrupt = 1;
        }
    }
    if (!interrupt) {
        if (mMotives.mMotives[7] < -99.0f)
            interrupt = 1;
        else if (mMotives.mMotives[9] < -99.0f)
            interrupt = 1;
        else if (mMotives.mMotives[5] < -99.0f)
            interrupt = 1;
    }
    if (!interrupt) {
        if (mActionQueue.Count() != 0)
            interrupt = mActionQueue.At(0)->GetRunAsSub();
    }
    return interrupt;
}

// Primitive 0x3E. A stub on PS2 as on Wii: it stops the tree with error 0x63. Written as a
// check that always fails: TREE_ERROR without the do/while is 12 words off, and with it 4.
long cXPerson::TrySocialMode(StackElem *elem, XPrimParam *param)
{
    TREE_CHECK(this, false, 0x63, return -1);
    return -1;
}

// Primitive 0x1E. The frame's object (error 0x15 without one) runs the action tree of its
// tree-table entry at variable 0x14 (error 0x16 when there is none), and that becomes the
// Sim's current action.
//
// NON_MATCHING: 81 of 98 game words aligned. The game shares one tail (the mError store and
// the Error call) between the two error paths and loads the frame's object ID twice; here
// each error path is whole and the ID stays in a1, and the GosubObjectTree test branches the
// other way. Tried: TREE_ERROR (86 words off), this TREE_ERROR_LOOP form, TREE_CHECK on
// each test, the always-failing TREE_CHECK that matched TrySocialMode inside each if, and the
// success path inside if (GosubObjectTree(...)).
#ifdef NON_MATCHING
long cXPerson::TryGosubFoundAction(StackElem *elem)
{
    if (elem->mStackObject == 0) {
        TREE_ERROR_LOOP(0x15);
        return -1;
    }
    cXObject *object = GetObjectFromID(elem->mStackObject);
    if (object == 0)
        return 0;
    TreeTab *tab = object->mSelector->GetTreeTab();
    if (tab == 0)
        return 0;
    s16 index = GetData(0x14);
    TreeTableEntry *entry = (TreeTableEntry *)tab->GetEntry(index);
    if (entry == 0) {
        TREE_ERROR_LOOP(0x16);
        return -1;
    }
    s16 tree = entry->GetActionTreeID();
    s16 params[4];
    memset(params, 0, sizeof(params));
    if (!GosubObjectTree(object, params, tree, false))
        return -1;
    InteractionStorage storage;
    Interaction *action = (Interaction *)&storage;
    action->ConstructOutOfLine(this, object, index, 2);
    action->SetStackVars(params);
    SetCurrentAction(*action);
    action->DestroyOutOfLine(2);
    return 3;
}
#endif

void cXPerson::SetMotive(int index, f32 value)
{
    mMotives.mMotives[index] = value;
}

// Wii body: removes the queued actions from the back, stopping at the first that won't go.
// The running action stays.
bool cXPerson::CancelAllButLastActions()
{
    for (int i = CountActions(false) - 1; i >= 0; i--) {
        if (!RemoveAction(GetIndAction(i, false)->GetID()))
            return false;
    }
    return true;
}

// The action goes in at the front of the queue as the running one.
void cXPerson::SetCurrentAction(const Interaction &action)
{
    field_0x538 = 1;
    mActionQueue.Insert(action, 0);
    UpdateCurrentAction();
}

// The running action leaves the queue. One that ran as a sub-action leaves the next one
// running; an empty queue has none.
void cXPerson::CompleteCurrentAction()
{
    if (field_0x538) {
        if (mActionQueue.At(0)->GetRunAsSub())
            field_0x538 = 1;
        else
            field_0x538 = 0;
        mActionQueue.Remove(0);
        if (mActionQueue.Count() == 0 && field_0x538)
            field_0x538 = 0;
        UpdateCurrentAction();
    }
}

// Skips the first action that is not running.
void cXPerson::DeleteTopAction()
{
    u32 pending = GetPendingAction();
    if (mActionQueue.Count() > pending)
        ActionSkipped(*mActionQueue.At(pending));
}

// Shown in the queue: it has an icon and is not hidden; a continuation only while it runs.
int ActionQueue::IsVisibleAction(const Interaction &action) const
{
    int shown = 0;
    if (action.GetIconObject())
        shown = !action.GetHidden() ? 1 : 0;
    if (shown && action.GetContinuation()) {
        if (Count() == 0)
            return 0;
        if (&action != &mActions[mHead % 12])
            shown = 0;
    }
    return shown;
}

int cXPerson::IsSelected()
{
    return (mMiscFlags >> 1) & 1;
}

void cXPerson::SetHilite(int hilite)
{
    hilite &= 0x1f;
    if (hilite) {
        if ((mMiscFlags & 0x1f) == 0)
            AttachToHUD(true);
    } else {
        if (mMiscFlags & 0x1f)
            AttachToHUD(false);
    }
    cXObject::SetHilite(hilite);
}

bool cXPerson::IsPrimarySim(int which)
{
    Neighbor *neighbor = _gd.GetPlayer()->GetPrimaryNeighbor();
    if ((u32)(which + 1) <= 1 && neighbor && GetNeighborID() == neighbor->mID)
        return 1;
    return 0;
}

void cXPerson::SendActionQueueToSimSwitcher()
{
    mActionQueue.SendAllActionsToSimSwitcher();
}

cXObject *cXPerson::GetCurrentInteractionStackObject()
{
    if (field_0x538)
        return mActionQueue.At(0)->GetStackObjectOutOfLine();
    return 0;
}

cXPerson *cXPerson::GetInteractionPerson()
{
    Interaction *action;
    if (field_0x538)
        action = mActionQueue.At(0);
    else
        action = &s_emptyCurrentInteraction;
    cXObject *object = action->GetIconObject();
    if (object)
        return object->GetPerson();
    return 0;
}

CCollisionGrid *cXPerson::GetStaticCollisionGrid()
{
    if (m_sCollisionGrid == 0)
        m_sCollisionGrid = new CCollisionGrid;
    return m_sCollisionGrid;
}

void cXPerson::DeleteCollisionGrid()
{
    delete m_sCollisionGrid;
    m_sCollisionGrid = 0;
}

// Wii: DisableHUDAccess, inlined on PS2.
inline void ActionQueue::DisableHUDAccess()
{
    if (!mHudOff) {
        if (_gd.mHud)
            _gd.mHud->RemoveAllActions();
        mHudOff = 1;
        field_0x309 = 0xff;
    }
}

// Only the player's Sim can have its actions on the HUD.
void cXPerson::AttachToHUD(bool attach)
{
    if (this != _globals.mPlayerPerson)
        attach = false;
    if (attach)
        mActionQueue.EnableHUDAccess();
    else
        mActionQueue.DisableHUDAccess();
}

void cXPerson::UpdatetoNewPersonData(s16 *data, bool toPerson)
{
    int i;
    if (toPerson) {
        for (i = 0; i < 0x24; i++)
            mPersonData[i] = data[TranslasteToOldPersonDataIndex(i, true)];
    } else {
        for (i = 0; i < 0x24; i++)
            data[TranslasteToOldPersonDataIndex(i, true)] = mPersonData[i];
    }
}

bool cXPerson::isValidPersonDataField(s16 index)
{
    return TranslasteToNewPersonDataIndex(index, false) != -1;
}

int cXPerson::TranslasteToNewPersonDataIndex(int index, bool toNew)
{
    return sOldPersondataIndexArray[index];
}

int GetIndividualMemory(int memories, int index)
{
    return (memories >> (index * 3)) & 7;
}

// During play in a family's house, a Sim of the player's family; otherwise a resident.
bool cXPerson::IsSelectableByPlayer()
{
    if (!IsInWorldOutOfLine())
        return false;
    if (GetPersonData(0x22) & 1) {
        if (_globals.mPlayerPerson) {
            if (_globals.mPlayerPerson->mNeighbor->GetFamily()) {
                int number = _globals.mPlayerPerson->mNeighbor->GetFamily()->GetNumber();
                if (mNeighbor->GetFamily()->GetNumber() == number)
                    return true;
            }
        } else if (GetHouse()->IsResident(this)) {
            return true;
        }
    }
    return false;
}

// Whether whoever this Sim follows has moved off the path: another room, or further from where
// the path ends than the distance to them allows.
int cXPerson::FollowIsPathUpdated(cXObject *object)
{
    if (GetFixedWorld()->ResolveRoomID(mFollowPoint, 1) != (u16)object->GetData(0x1d))
        return 1;
    int distance = object->GetLocationRef().SquareDist(GetLocationRef());
    int moved = mFollowPoint.SquareDist(object->GetLocationRef());
    if (distance > 0x4000 && moved > 0x900)
        return 1;
    if (distance > 0x2400 && moved > 0x400)
        return 1;
    if (distance > 0x1000 && moved > 0x100)
        return 1;
    if (distance > 0x400 && moved > 0x80)
        return 1;
    if (distance > 0x100 && moved > 0)
        return 1;
    return 0;
}

// The ID of the first action from this one on that the HUD shows, 0 when none is.
u32 ActionQueue::FindVisualInsertGUID(u32 index) const
{
    ActionQueue *self = (ActionQueue *)this;
    for (; index < Count(); index++) {
        Interaction *action = self->At(index);
        if (self->IsVisibleInline(*action))
            return action->GetID();
    }
    return 0;
}

// Person data 0x13, 0x14, 0x1f, 0x20 and 0x21 start again for the new action.
void cXPerson::UpdateCurrentAction()
{
    ActionMenu::MenuInteraction storage;
    Interaction &current = (Interaction &)storage;
    if (field_0x538) {
        if (mActionQueue.Count() == 0)
            current = current;
        else
            current = *mActionQueue.At(0);
    } else {
        current = current;
    }
    if (current.GetStackObjectOutOfLine()) {
        SetPersonData(0x13, 0);
        SetPersonData(0x14, 0);
    }
    SetPersonData(0xe, current.GetPriority());
    mMotiveIncs.clear();
    if (GetPersonData(0x21)) {
        SetPersonData(0x21, 0);
        ComputeRect(GetLocationRef(), &mRect);
    }
    SetPersonData(0x20, 0);
    SetPersonData(0x1f, 0);
}

// Wii keeps SendActionToSimSwitcher as a function: AddActionToHUD for the other Sim's list.
inline void ActionQueue::SendActionToSimSwitcher(int index)
{
    GameData *gd = &_gd;
    if (!gd->mHud)
        return;
    Interaction *queued = At(index);
    if (!IsVisibleAction(*queued))
        return;
    ERShader *shader;
    u32 icon = GetShaderForObject(queued->GetIconObject(), &shader);
    if (!icon && !shader)
        return;
    u32 guid = FindVisualInsertGUID(index);
    gd->mHud->AddActionSimSwitcher(queued, queued->GetName(), icon, shader, guid);
    if (shader)
        shader->DelRef();
}

void ActionQueue::SendAllActionsToSimSwitcher()
{
    for (int i = 0; (u32)i < Count(); i++)
        SendActionToSimSwitcher(i);
}

// Name ours; its test is written out here on the Wii too.
static inline bool HUDAvailable()
{
    return _gd.mHud && _gd.mHud->IsActionQueueAvailable();
}
// The HUD's list is written again from the start.
void ActionQueue::EnableHUDAccess()
{
    bool available = HUDAvailable();
    if (available) {
        mHudOff = 0;
        if (_gd.mHud)
            _gd.mHud->RemoveAllActions();
        for (int i = 0; (u32)i < Count(); i++)
            AddActionToHUD(i);
    }
}
