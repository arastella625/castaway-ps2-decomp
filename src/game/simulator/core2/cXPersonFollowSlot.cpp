#include "game/simulator/core2/cXPerson.h"

#include "common/FastSqrt.h"
#include "game/animation/SAnimator2.h"

// Wii: FollowSimsParam. GetAllowFailureTrees is its name; the fields' are ours.
class FollowSimsParam {
public:
    s16 mData; // 0x00
    s16 mType; // 0x02  0 mData is a parameter, 1 a slot, 2 a global slot
    u8 mFlags; // 0x04  bit 0 no failure trees
    s16 mTreeID; // 0x06  run every 16 ticks with the distance left and the time; false stops the Sim. Name ours

    bool GetAllowFailureTrees() const { return (mFlags & 1) ^ 1; }
};

// The slot to follow to. 2 when there is one, -1 with an error when there isn't.
long cXPerson::FollowGetRoutingSlot(StackElem *elem, XPrimParam *primParam, cXObject *object, RoutingSlot **slot)
{
    FollowSimsParam *param = (FollowSimsParam *)primParam;
    if (param->mType == 0) {
        TREE_CHECK(this, param->mData >= 0 || param->mData < elem->mNumParams, 8, return -1);
        int index = elem->GetParams()[param->mData];
        if (!(index >= 0 && index < object->GetNumRoutingSlots())) {
            TREE_CHECK(this, false, 0x25, return -1);
        }
        *slot = object->GetRoutingSlot(index);
    } else if (param->mType == 1) {
        int index = param->mData;
        if (!(index >= 0 && index < object->GetNumRoutingSlots())) {
            TREE_CHECK(this, false, 0x25, return -1);
        }
        *slot = object->GetRoutingSlot(index);
    } else {
        if (param->mType != 2) {
            TREE_CHECK(this, false, 0x25, return -1);
        }
        int index = param->mData;
        if (!(index >= 0 && index < mModule->GetNumGlobalRoutingSlots())) {
            TREE_CHECK(this, false, 0x25, return -1);
        }
        *slot = mModule->GetGlobalRoutingSlot(index);
    }
    (*slot)->SetAllowFailureTrees(param->GetAllowFailureTrees());
    return 2;
}

#ifdef NON_MATCHING
// Wii's name. Primitive 0x47: keeps the Sim walking behind whoever is the stack object.
// 65 of 663 words differ, nearly all in register numbers. Where the new way is copied over the old, the game
// keeps `end` in two registers in both arms, set before the loops, and this code in one. Tried: a second
// variable, `end` worked out again in each arm or loop, loops counted by the new way's size, by node + i or by
// one shared counter, and the copying in an inline function.
long cXPerson::TryFollowSims(StackElem *elem, XPrimParam *primParam)
{
    FollowSimsParam *param = (FollowSimsParam *)primParam;
    ((SAnimator2 *)GetPerson()->mAnimator)->mWalkRunStyle = 2;
    if (!IsModelLoaded())
        return 2;
    if (elem->mWaiting == 0) {
        mFollowTicks = 0;
        mFollowFailures = 0;
        mFollowTime = 0;
        mFollowDone = false;
        mTemps[0] = 0;
    }
    mFollowTicks++;
    if (mFollowTicks & 8) {
        s16 params[4];
        params[0] = 0;
        params[1] = mFollowTime;
        if (GetCurrentRoute()) {
            int node = ((SAnimator2 *)mAnimator)->GetCurDestNode();
            int last = mPath.size() - 1;
            FTilePt from = GetLocationRef();
            f32 distance = 0.0f;
            for (; node < last; ++node) {
                FTilePt to = mPath[node];
                f32 x = from.mX * 0.0625f;
                f32 dx = to.mX * 0.0625f - x;
                f32 y = from.mY * 0.0625f;
                f32 dy = to.mY * 0.0625f - y;
                distance += fastsqrtf(dx * dx + dy * dy);
                from = to;
            }
            last = (int)distance;
            params[0] = last;
        }
        s16 temp = mTemps[0];
        if (!RunCheckTree(elem->mBehavior, elem->mStackObject, param->mTreeID, params))
            mFollowDone = true;
        mTemps[0] = temp;
    }
    if (mFollowTicks > 24) {
        mFollowTicks = 0;
        mFollowTime++;
    }
    cXObject *object = mModule->GetObjectFromID(elem->mStackObject);
    TREE_CHECK(this, object, 0x35, return -1);
    if (elem->mWaiting == 0 || elem->mWaiting == 0x15) {
        if (mFollowDone)
            return 1;
        int distance = object->GetLocationRef().SquareDist(GetLocationRef());
        mTemps[0]++;
        if (distance < 0x400 && mTemps[0] < 8) {
            elem->mWaiting = 0x15;
            return 2;
        }
        if (distance < 0x100 && mTemps[0] < 16) {
            elem->mWaiting = 0x15;
            return 2;
        }
        mTemps[0] = 0;
        mFollowPoint = object->GetLocationRef();
        RoutingSlot *slot = 0;
        if (!FollowGetRoutingSlot(elem, primParam, object, &slot))
            return 0;
        long result = GotoRoutingSlot(object, slot, (int &)elem->mWaiting);
        if (result == 1)
            return 2;
        return result;
    }
    if (!mFollowDone) {
        XRoute *route = GetCurrentRoute();
        if (!route) {
            mFollowPoint = object->GetLocationRef();
            elem->mWaiting = 0x15;
            return 2;
        }
        if (FollowIsPathUpdated(object) && ((SAnimator2 *)mAnimator)->mFollowStage == 3) {
            if (object->GetLocationRef().SquareDist(GetLocationRef()) < 0x180) {
                mPath.resize(((SAnimator2 *)mAnimator)->GetCurDestNode());
                mPath.push_back(GetLocationRef());
                mPath.push_back(object->GetLocationRef());
            } else {
                // The way so far stays up to the node the Sim is heading for, and the new one follows.
                route->BuildGoalList();
                int node = ((SAnimator2 *)mAnimator)->GetCurDestNode();
                if (mPath[node].SquareDist(GetLocationRef()) < 0x100) {
                    route->SetStartPt(mPath[node]);
                } else {
                    f32 x = mTileX * 0.0625f;
                    f32 dx = mPath[node].mX * 0.0625f - x;
                    f32 y = mTileY * 0.0625f;
                    f32 dy = mPath[node].mY * 0.0625f - y;
                    f32 length = fastsqrtf(dx * dx + dy * dy);
                    dx /= length;
                    dy /= length;
                    x += dx;
                    y += dy;
                    FTilePt start;
                    start.mX = (int)(x * 16.0f);
                    start.mY = (int)(y * 16.0f);
                    route->SetStartPt(start);
                }
                if (route->FindPath((TileList &)field_0x5ac, 1000)) {
                    field_0x5ac.push_back(object->GetLocationRef());
                    int size = mPath.size();
                    int end = node + field_0x5ac.size();
                    if (end < size) {
                        int i = 0;
                        for (int to = node; to < end; ++i, ++to)
                            mPath[to] = field_0x5ac[i];
                        mPath.resize(end);
                    } else {
                        int i = 0;
                        for (int to = node; to < size; ++i, ++to)
                            mPath[to] = field_0x5ac[i];
                        for (int to = size; to < end; ++i, ++to)
                            mPath.push_back(field_0x5ac[i]);
                    }
                    field_0x5ac.resize(0);
                    mFollowPoint = object->GetLocationRef();
                }
            }
        }
    } else if (((SAnimator2 *)mAnimator)->mFollowStage == 3) {
        int node = ((SAnimator2 *)mAnimator)->GetCurDestNode();
        FTilePt next = mPath[node];
        mPath.resize(node);
        mPath.push_back(GetLocationRef());
        mPath.push_back(next);
    } else if (!GetCurrentRoute()) {
        return 1;
    }
    long result = GotoRoutingSlot(object, 0, (int &)elem->mWaiting);
    if (mFollowDone)
        return result;
    if (result == 1)
        return 2;
    if (result == 0) {
        if (mFollowFailures > 10)
            return 0;
        mFollowFailures++;
    }
    return result;
}
#endif
