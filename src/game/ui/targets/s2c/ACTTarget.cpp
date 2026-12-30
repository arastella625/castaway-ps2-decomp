#include "game/ui/targets/s2c/ACTTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UI2D.h"
#include "game/ui/core/UIReflow.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/interactor/InteractorManager.h"
#include "game/ui/core/UIScreenManager.h"
#include "engine/graphics/ERShader.h"
#include "game/GameData.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/targets/s2c/H2DTarget.h"

ACTTarget::~ACTTarget()
{
    while (mQueue.size()) {
        eastl::list<iqRecord *, eastl::allocator>::iterator it = mQueue.begin();
        iqRecord *record = *it;
        mQueue.erase(it);
        delete record;
    }
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x3d);
    UIObjectBaseClean();
}

// Shows or hides the movie, and gives the waiting actions the places that are free.
void ACTTarget::Update()
{
    if (mLoaded) {
        if (InteractorModule::InteractorManager::GetSingleton()->IsInitialized()) {
            if (!mShown)
                ShowActionQueue();
        } else {
            HideActionQueue();
        }
        if (mWanted && _gd.mHud->ShouldH2DBeVisible() != true)
            HideActionQueue();
        if (!mMoviePending) {
            if (mWanted && !mShown) {
                UIReflow reflow;
                reflow.ResetVisibility("AQU", true);
                reflow.OpenTweenBlock("AQU", 0x113, 0, "AQU_show_callback");
                reflow.Tween_X(0);
                reflow.Tween_Y(0);
                reflow.Tween_Alpha(0xff);
                reflow.SubmitTweenBlock();
                mShown = true;
                mMoviePending = true;
            } else if (!mWanted && mShown) {
                UIReflow reflow;
                reflow.OpenTweenBlock("AQU", 200, 0, "AQU_hide_callback");
                reflow.Tween_X(0);
                reflow.Tween_Y(0x80);
                reflow.Tween_Alpha(0);
                reflow.SubmitTweenBlock();
                mMoviePending = true;
            }
        }
        if (mQueue.size()) {
            ACTRecord *place;
            do {
                eastl::list<iqRecord *, eastl::allocator>::iterator it = mQueue.begin();
                place = GetRecord();
                if (place) {
                    iqRecord *record = *it;
                    mQueue.erase(it);
                    if (_globals.mPlayerPerson == record->mPerson)
                        PlaceItem(place, record->mAction, record->mID, record->mPerson, record->mName,
                                  record->mIcon, record->mShader, record->mInsertGUID);
                    delete record;
                }
            } while (mQueue.size() && place);
        }
    }
}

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

// Puts an action on a free item of the movie and slides it in from the right.
void ACTTarget::PlaceItem(ACTRecord *record, const Interaction *action, int id, cXPerson *person,
                          const BString2 &name, u32 icon, ERShader *shader, u32 insertGUID)
{
    record->mAction = action;
    record->mID = id;
    record->mPerson = person;
    if (shader)
        Install2DObject(record->mPictureName, shader, 0);
    else
        Install2DObject(record->mPictureName, icon, 0);
    Install2DObject(record->mIconName, 0xDD35680E, 0);
    bool placed = false;
    if (!mFirst) {
        placed = true;
        mFirst = record;
        mLast = record;
        record->mNext = 0;
        record->mPrev = 0;
        DebugListValidation();
    } else if (insertGUID) {
        ACTRecord *next = mFirst;
        do {
            if (next->mID == insertGUID) {
                record->mPrev = next->mPrev;
                record->mNext = next;
                placed = true;
                if (next->mPrev)
                    next->mPrev->mNext = record;
                else
                    mFirst = record;
                next->mPrev = record;
                DebugListValidation();
            }
            next = next->mNext;
        } while (next && !placed);
    }
    if (!placed) {
        mLast->mNext = record;
        record->mPrev = mLast;
        mLast = record;
        record->mNext = 0;
        DebugListValidation();
    }
    record->mUsed = 1;
    record->field_0x8 = 0;
    record->mRemoved = 0;
    record->mPlace = -1;
    ReOrderActionQueue();
    UIReflow reflow;
    reflow.OpenReflowBlock();
    reflow.Reflow_Id(record->mItemName);
    record->mShownX = record->mX + 0x80;
    record->mShownY = record->mY;
    reflow.Reflow_X(record->mShownX);
    reflow.Reflow_Y(record->mShownY);
    reflow.Reflow_Alpha(0);
    reflow.Reflow_Visibility(true);
    reflow.Reflow_Id(record->mIconName);
    reflow.Reflow_ColorOnlyOverride(0xffffff);
    reflow.SubmitReflowBlock();
    reflow.OpenTweenBlock(record->mItemName, 250, 0, record->mCallback);
    reflow.Tween_X(record->mX);
    reflow.Tween_Y(record->mY);
    reflow.Tween_Alpha(0xff);
    reflow.SubmitTweenBlock();
    record->mTweening = 1;
    record->mShownX = record->mX;
    record->mShownY = record->mY;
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

// Numbers the places again and changes the frame of what comes to or leaves the first.
void ACTTarget::ReOrderActionQueue()
{
    int place = 0;
    for (ACTRecord *record = mFirst; record; record = record->mNext) {
        if (!record->field_0x8 && !record->mRemoved) {
            if (record->mPlace != place) {
                if (place == 0)
                    Install2DObject(record->mIconName, 0x3EF13377, 0);
                else if (record->mPlace == 0)
                    Install2DObject(record->mIconName, 0xDD35680E, 0);
                record->mPlace = place;
                record->mX = (int)mPlaces[place].mX;
                record->mY = (int)mPlaces[place].mY;
            }
            place++;
            if (place >= 9)
                place = 8;
        }
    }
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

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

void ACTTarget::SetVariable(const char *name, const char *value)
{
    if (strncmp("AQU_item_tween", name, 14) == 0) {
        u32 index = 0;
        Sscanf(name + 14, "%d", &index);
        if (index < 18) {
            mRecords[index].mTweening = 0;
            if (mRecords[index].field_0x8 != 0) {
                mRecords[index].mUsed = 0;
                mRecords[index].field_0x8 = 0;
                mRecords[index].mRemoved = 0;
            }
        }
    } else if (strcmp("AQU_show_callback", name) == 0) {
        mMoviePending = false;
    } else if (strcmp("AQU_hide_callback", name) == 0) {
        mMoviePending = false;
        UIReflow reflow;
        reflow.ResetVisibility("AQU", false);
        mShown = false;
    }
}

int ACTTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("AQU_exists", name) == 0) {
        mLoaded = true;
        strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}

void ACTTarget::ShowActionQueue()
{
    mWanted = true;
}

void ACTTarget::HideActionQueue()
{
    mWanted = false;
}

ACTTarget::ACTRecord *ACTTarget::GetRecord()
{
    bool found = false;
    int i = 0;
    do {
        if (!mRecords[i].mUsed)
            found = true;
        else
            i++;
    } while ((i < 18) & !found);
    if (!found)
        return 0;
    return &mRecords[i];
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
