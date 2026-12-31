#ifdef NON_MATCHING
#define CTILEPT_DECLARE_ONLY // the game calls the constructor and destructor in Cleanup
#endif
#include "game/simulator/core2/cXPerson.h"

#include "game/animation/SAnimator2.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Motives.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"

// Wii: sMoodCurvesSetup, and the three sets of mood curves; the sets' names are ours.
extern int sMoodCurvesSetup;                 // 0x49233C
extern MotiveCurveArray<10> sMoodCurvesA;    // 0x5101C8
extern MotiveCurveArray<10> sMoodCurvesB;    // 0x510298
extern MotiveCurveArray<10> sMoodCurvesC;    // 0x510368

static inline void FreeCurves(MotiveCurveSet &set)
{
    for (int i = 0; i < set.size(); i++)
        set[i].SetMaxPoints(0);
}

void cXPerson::CleanupMotiveStatics()
{
    if (sMoodCurvesSetup) {
        FreeCurves(sMoodCurvesA);
        FreeCurves(sMoodCurvesB);
        sMoodCurvesSetup = 0;
        FreeCurves(sMoodCurvesC);
        sMoodCurvesSetup = 0;
    }
}

// A Sim whose definition has its own curves (word 0x33) loads those; the rest take the global
// ones for their species.
void cXPerson::LoadMotiveEffects()
{
    if (mDef[0x33]) {
        mMotiveCurves->LoadFromFile(mSelector->mBehavior->GetNamespaceID(), mDef[0x33]);
    } else {
        s16 id;
        switch (GetSimType()) {
        case 0:
            id = 0x1f5;
            break;
        case 2:
            id = 0x1f7;
            break;
        case 3:
        case 4:
            id = 0x1f9;
            break;
        case 1:
            id = 0x1fb;
            break;
        case 5:
            id = 0x1f7;
            break;
        default:
            return;
        }
        mMotiveCurves->LoadFromFile(mSelector->mBehavior->GetGlobNamespaceID(), id);
    }
}

// Wii: a second file-local sMotiveCurveMap, the motive of each curve of a set. Motives.cpp has the
// other, so the name here is ours.
extern const int sMoodCurveMap[]; // 0x4B8858

#ifdef NON_MATCHING
// 77 of 103 words line up (21 differ): in all three loops the counter and the byte offset take
// $s0 and $s1 the other way round. Tried: a counter for each loop, the loop as an inline taking the
// set by pointer and by reference, a pointer that walks the map, the curve as a reference, the
// motive as a local, do/while around the body, its first call and its second, a while loop, unsigned and
// s16 counters, and the element through begin(), a pointer sum and a byte offset.
void cXPerson::InitializeMotiveStatics()
{
    if (!sMoodCurvesSetup) {
        MotiveCurveSet *set = &sMoodCurvesA;
        int i;
        for (i = 0; i < set->size(); i++) {
            (*set)[i].SetMotive(sMoodCurveMap[i]);
            (*set)[i].SetMaxPoints(5);
        }
        set->LoadFromFile(sGlobNamespaceID, 0x1f6);
        set = &sMoodCurvesB;
        for (i = 0; i < set->size(); i++) {
            (*set)[i].SetMotive(sMoodCurveMap[i]);
            (*set)[i].SetMaxPoints(5);
        }
        set->LoadFromFile(sGlobNamespaceID, 0x1fc);
        set = &sMoodCurvesC;
        for (i = 0; i < set->size(); i++) {
            (*set)[i].SetMotive(sMoodCurveMap[i]);
            (*set)[i].SetMaxPoints(5);
        }
        set->LoadFromFile(sGlobNamespaceID, 0x1f8);
        sMoodCurvesSetup = 1;
    }
}
#endif

// Wii's names.
extern int gInteractionRandCount; // 0x49231C

int cXPerson::CalcInteractionRandCount()
{
    if (sUseScalingInteractionRange) {
        f32 lowest = 100.0f;
        for (int i = 0; i < 10; i++) {
            int motive = sMoodCurveMap[i];
            if (motive == 13)
                continue;
            if (motive == 10 && GetSimType() != 2)
                continue;
            if (motive == 12 && !IsDog())
                continue;
            if (mMotives.mMotives[motive] < lowest)
                lowest = mMotives.mMotives[motive];
        }
        lowest += 100.0f;
        lowest = lowest * 0.005f * gInteractionRandCount;
        lowest += 0.75f;
        int count = (int)lowest;
        return count > 0 ? count : 1;
    }
    return gInteractionRandCount;
}

// Wii's name. The mood: the mean of the motives, each weighed by its curve's value.
// BUG: types 2, 3 and 4 (the animals) have no curves, and go on with a null set.
void cXPerson::CalcHappy()
{
    MotiveCurveSet *curves = 0;
    f32 total = 0.0f;
    f32 weights = 0.0f;
    switch (GetSimType()) {
    case 0:
        curves = &sMoodCurvesA;
        break;
    case 1:
        curves = &sMoodCurvesB;
        break;
    case 5:
        curves = &sMoodCurvesC;
        break;
    case 2:
    case 3:
    case 4:
        break;
    default:
        return;
    }
    for (MotiveCurve *i = curves->begin(); i != curves->end(); ++i) {
        f32 motive = mMotives.mMotives[i->mMotive];
        f32 value = i->GetValue(motive);
        weights += value;
        total += motive * value;
    }
    mMotives.mMotives[3] = total / weights;
}

#ifdef NON_MATCHING
// cXPerson::Cleanup, 0x1B0D68, 542 words. Can't be checked in: its last loop, over DeleteTopAction, is
// five instructions and ends in a branch the compiler leaves in reorder mode, which asm_filter.py
// refuses, though it is the game's code already. With that loop padded out, 504 of 542 words line up; the rest
// is IsUsing's registers (the game computes &mRoutes and &mActionQueue before its first loop, and
// keeps the result in a0) and mSelector in v1 before the Reset call. Tried: the result as an early
// return, one expression, int, and not set at first (as here, the best).
// The action run to its end at once, and the Sim running it (cXPerson::RunImmediateAction).
extern Interaction *sImmediateAction;
extern cXPerson *sImmediatePerson;

inline int cXObject::GetTreeID(ObjEntryPoint entry)
{
    return mSelector->GetFnTable()->HasFunction(entry);
}

// Whether the Sim runs one of the object's trees or has it in its action.
inline bool cXPerson::IsRunning(cXObject *object)
{
    bool running = false;
    for (ObjectRecord *record = mObjectRecords.begin(); record != mObjectRecords.end(); ++record) {
        if (record->mObject == object)
            running = true;
    }
    bool result = false;
    if (running || (field_0x538 && mActionQueue.At(0)->GetIconObject() == object))
        result = true;
    return result;
}

// The same, or is on its way to it. No object stands for all of them.
inline bool cXPerson::IsUsing(cXObject *object)
{
    bool result;
    if (object) {
        result = IsRunning(object);
        if (!result) {
            for (XRoute *route = mRoutes.begin(); route != mRoutes.end(); ++route) {
                if (route->mDest == object) {
                    result = true;
                    break;
                }
            }
        }
    } else {
        result = true;
    }
    return result;
}

// Takes the Sim out of whatever it is doing with an object, or out of everything with no object:
// its trees and actions, its routes, its animation, and its place if that is off the lot.
void cXPerson::Cleanup(cXObject *object)
{
    if (mMiscFlags & 0x800)
        return;
    SetMiscFlag(0x800, true);

    bool cleanObjects = (!object && !(mMiscFlags & 0x1000)) || (object && !(object->mMiscFlags & 0x1000));
    if (IsUsing(object)) {
        while (mObjectRecords.size() != 0) {
            ObjectRecord *last = mObjectRecords.end() - 1;
            int size = last->mStackSize - 1;
            cXObject *top = last->mObject;
            while (mStack.GetStackSize() > size) {
                mStack.Pop();
                StackJustPopped();
            }
            if (cleanObjects) {
                mModule->CleanupPeople(top);
                top->Cleanup(0);
            }
        }
        mAnimator->SetPixelated(0);
        mAnimator->Reset();
        mAnimator->ResetSuits();
        SetPersonData(0xb, GetPersonData(0xb) & ~0x80);
        if (GetPersonData(2) == 1) {
            if (IsFemale())
                SetPersonData(0xb, GetPersonData(0xb) | 2);
            SetPersonData(0xb, GetPersonData(0xb) | 1);
        }
        if (!(mMiscFlags & 0x40))
            ((ESim *)mISimInstance)->mAnimController.StopAllTracks();
        mSpriteSlots[0].ActivateForTicks(0);
        mRoutes.clear();
        RemoveAllFromRoutingQueue(this);
        mInRoutingQueue = 0;
        RemoveAllFromTrappedQueue(this);
        field_0x5ec = 0;
        SetPersonData(0x20, 0);
        SetPersonData(0x1f, 0);

        FTilePt tile = GetLocationRef();
        int level = mLevel;
        Pickup();
        if (!(mMiscFlags & 0x40)) {
            if (GetFixedWorld()->OutOfBounds(CTilePt(tile, 0))) {
                FTilePt::SetInteger(&tile.mX, GetFixedWorld()->GetXSize() / 2);
                FTilePt::SetInteger(&tile.mY, GetFixedWorld()->GetYSize() / 2);
                tile.CenterOnTile();
            }
            if (GetPersonData(0) != 0 || GetPersonData(0x1d) != 0 || !CanPlace(tile, level, 0, 0)) {
                FindGoodLocationParams params;
                params.SetStartLocation(tile, level);
                params.SetStayInRoom(true);
                params.SetPreferEmptyTiles(false);
                if (!FindGoodLocation(params, &tile)) {
                    params.SetStayInRoom(false);
                    FindGoodLocation(params, &tile);
                }
            }
            Place(tile, level, 0, 0);
            ForceLocation();
        }
        SetPersonData(0, 0);
        SetPersonData(0x1b, 0);
        SetData(0x22, 0);
        SetData(9, 0);
        TreeSim::Reset(mSelector->mBehavior, GetTreeID((ObjEntryPoint)1));
        RunTree((ObjEntryPoint)3, 0, 0);
        CompleteCurrentAction();
        ForceLocation();
        if (sImmediateAction && this == sImmediatePerson)
            SetPersonData(0xe, -100);
        else
            SetPersonData(0xe, 0);
    }

    if (object) {
        int index = 0;
        if (field_0x538) {
            Interaction *action = mActionQueue.At(0);
            if (action->GetStackObjectOutOfLine() == object) {
                CompleteCurrentAction();
            } else {
                if (action->GetIconObject() == object)
                    mActionQueue.SetIconObject(0, 0);
                index = 1;
            }
        }
        while (index < (int)mActionQueue.Count()) {
            Interaction *action = mActionQueue.At(index);
            if (action->GetStackObjectOutOfLine() == object || action->GetIconObject() == object)
                mActionQueue.Remove(index);
            else
                index++;
        }
        if (object->GetType() == 2) {
            for (XRoute *route = mRoutes.begin(); route != mRoutes.end(); ++route) {
                if (route->mMovingPerson == object) {
                    route->mMoveSuccess = 1;
                    route->mMovingPerson = 0;
                    route->field_0x98 = 0;
                }
            }
        }
    } else {
        while (mActionQueue.Count() != 0)
            DeleteTopAction();
    }
    SetMiscFlag(0x800, false);
}
#endif
