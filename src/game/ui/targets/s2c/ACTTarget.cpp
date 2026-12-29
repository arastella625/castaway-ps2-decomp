#include "game/ui/targets/s2c/ACTTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UI2D.h"
#include "game/ui/core/UIReflow.h"
#include "common/EGlobal.h"
#include "engine/graphics/ERShader.h"
#include "game/GameData.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/targets/s2c/H2DTarget.h"

// Queues one of the player's actions, unless it already waits or has a place.
void ACTTarget::AddAction(const Interaction *action, const BString2 &name, u32 icon, ERShader *shader,
                          u32 insertGUID)
{
    if (action->HasID() && _globals.mPlayerPerson == (cXPerson *)action->GetPerson()) {
        bool queued = false;
        for (eastl::list<iqRecord *, eastl::allocator>::iterator it = mQueue.begin();
             it != mQueue.end() && !queued; it++) {
            iqRecord *record = *it;
            if (record->mID == action->GetID() && record->mPerson == (cXPerson *)action->GetPerson())
                queued = true;
        }
        if (!queued) {
            for (ACTRecord *place = mFirst; place; place = place->mNext) {
                if (place->mID == action->GetID())
                    return;
            }
            mQueue.push_back(new iqRecord(action, action->GetID(), (cXPerson *)action->GetPerson(), name,
                                          icon, shader, insertGUID));
            // Emits nothing. The new node's last store stays out of the branch's delay slot, as at
            // the end of ListNodeBase::remove (common/eastl.h).
            asm volatile("");
            if (shader)
                shader->AddRef();
        }
    }
}

// Takes an action out of the queue, or marks its place removed.
void ACTTarget::RemoveAction(const Interaction *action)
{
    if (mQueue.size()) {
        bool found = false;
        eastl::list<iqRecord *, eastl::allocator>::iterator it = mQueue.begin();
        do {
            iqRecord *record = *it;
            if (record->mID == action->GetID() && record->mPerson == (cXPerson *)action->GetPerson()) {
                found = true;
                // BUG: `it` stays on the freed node, and the loop's end reads it.
                mQueue.erase(it);
                delete record;
            }
        } while (++it != mQueue.end() && !found);
        if (found)
            return;
    }
    ACTRecord *record = mFirst;
    bool removed = false;
    do {
        if (!record)
            break;
        if (record->mID == action->GetID() && record->mPerson == (cXPerson *)action->GetPerson()) {
            if (!record->mPrev) {
                mFirst = record->mNext;
                if (mFirst)
                    mFirst->mPrev = 0;
                else
                    mLast = 0;
            } else {
                record->mPrev->mNext = record->mNext;
                if (record->mNext)
                    record->mNext->mPrev = record->mPrev;
                if (record == mLast)
                    mLast = record->mPrev;
            }
            removed = true;
            if (mCancelRecord == record) {
                if (record->mNext) {
                    mLastCancelRecord = 0;
                    mCancelRecord = record->mNext;
                    UpdateCancelModeWidgets();
                } else {
                    ExitCancelMode();
                }
            }
            DebugListValidation();
            record->mY = (int)mPlaces[record->mPlace].mY + 0x80;
            record->mRemoved = 1;
            if (record->mPlace == 0)
                Install2DObject(record->mIconName, 0xDD35680E, 0);
            ReOrderActionQueue();
        } else {
            record = record->mNext;
        }
    } while (!removed);
}

// Moves the "AQU_SelectorIcon" frame to the action the cancel cursor is on and puts the two
// cancel pictures on it and on the one the cursor left.
void ACTTarget::UpdateCancelModeWidgets()
{
    if (mCancelRecord || mLastCancelRecord) {
        UIReflow reflow;
        if (mCancelRecord) {
            reflow.OpenReflowBlock();
            reflow.Reflow_Id("AQU_SelectorIcon");
            reflow.Reflow_Visibility(true);
            reflow.Reflow_X(mCancelRecord->mX - 18);
            reflow.Reflow_Y(mCancelRecord->mY - 46);
            reflow.SubmitReflowBlock();
            Install2DObject(mCancelRecord->mIconName, 0x3ABEFC5A, 0);
        }
        if (mLastCancelRecord)
            Install2DObject(mLastCancelRecord->mIconName, 0xDD35680E, 0);
    }
}

void ACTTarget::DebugListValidation() const
{
}

const Interaction *ACTTarget::GetInteractionFromID(int id) const
{
    cXPerson *person = _globals.mPlayerPerson;
    int count = person->CountActions(true);
    for (int i = 0; i < count; i++) {
        Interaction *action = person->GetIndAction(i, true);
        if (action->GetID() == id)
            return action;
    }
    return 0;
}

// Takes the cursor off the queue and gives the d-pad back to the HUD.
void ACTTarget::ExitCancelMode()
{
    mCancelMode = 0;
    mLastCancelRecord = mCancelRecord;
    mCancelRecord = 0;
    UpdateCancelModeWidgets();
    UIReflow reflow;
    reflow.ResetVisibility("AQU_SelectorIcon", false);
    _gd.mHud->ACTCancelModeExited();
}

inline const Interaction *ACTTarget::GetInteractionFromIDInline(int id) const
{
    cXPerson *person = _globals.mPlayerPerson;
    int count = person->CountActions(true);
    for (int i = 0; i < count; i++) {
        Interaction *action = person->GetIndAction(i, true);
        if (action->GetID() == id)
            return action;
    }
    return 0;
}

// Cancels the action the cursor is on and moves the cursor to a neighbour, the next one first.
void ACTTarget::CancelCurrentObject()
{
    if (mCancelRecord && !mCancelRecord->field_0x8 && !mCancelRecord->mRemoved) {
        mCancelRecord->mAction = GetInteractionFromIDInline(mCancelRecord->mID);
        if (mCancelRecord->mAction) {
            cXPerson *person = (cXPerson *)mCancelRecord->mAction->GetPerson();
            if (!mCancelRecord->mAction->GetCancelled()) {
                ACTRecord *record = mCancelRecord;
                person->RemoveAction(record->mID);
                UIAUDIO::Instance()->PlaySound(0x374BDCEA);
                if (mCancelMode) {
                    if (record && record->mNext && record->mNext->field_0x0 < 9) {
                        mLastCancelRecord = 0;
                        mCancelRecord = record->mNext;
                        UpdateCancelModeWidgets();
                    } else if (record && record->mPrev) {
                        mLastCancelRecord = 0;
                        mCancelRecord = record->mPrev;
                        UpdateCancelModeWidgets();
                    } else {
                        ExitCancelMode();
                    }
                }
            } else {
                UIAUDIO::Instance()->PlaySound(0x2AAFF358);
            }
        }
    }
}

ACTTarget::iqRecord::~iqRecord()
{
    if (mShader)
        mShader->DelRef();
}
