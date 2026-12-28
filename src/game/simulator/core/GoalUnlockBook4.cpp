#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/simulator/core/GoalUnlock.h"
#include "game/simulator/core/Plan.h"
#include "game/ui/core/UIAUDIO.h"

// Opens the plans of a goal, page or book. When there are none to open, the sound for one that
// is completed plays here.
static inline void CompleteGoal(s16 group)
{
    if (!PlanManager::GetInstance()->UnlockGroupPlan(group, false))
        UIAUDIO::Instance()->PlaySound(0xF72F0A3C);
}

s16 GoalUnlock::CheckBook4()
{
    int book = 1;
    int page = 1;
    int goal;
    int index = GetUnlockIndex(kPage, 0x29);
    if (mStatus[index] == 0) {
        mStatus[index] = 1;
        if (_globals.mHouse->GetLotNum() < 12) {
            UIAUDIO::Instance()->PlaySound(0xFC510AC7);
            return 0x3f;
        }
    }
    if (mStatus[index] == 1) {
        goal = GetUnlockIndex(kGoal, 0x19b);
        if (mStatus[goal] == 2) {
            CompleteGoal(0x19b);
            mStatus[goal] = 3;
            return 0x46;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(0x19c);
            mStatus[goal] = 3;
            return 0x47;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(0x19d);
            mStatus[goal] = 3;
            return 0x48;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            mStatus[index] = 3;
            CompleteGoal(0x29);
            return 0x49;
        }
    }
    index++;
    page = 1;
    if (mStatus[index] == 0) {
        if (IsCompleted(kMotive, 0x13)) {
            PlanManager::GetInstance()->UnlockGroupPlan(0x34a, false);
            mStatus[index] = 1;
            return 0x4a;
        }
        page = 0;
    }
    if (mStatus[index] == 1) {
        goal = GetUnlockIndex(kGoal, 0x1a5);
        if (mStatus[goal] == 2) {
            CompleteGoal(0x1a5);
            mStatus[goal] = 3;
            return 0x4b;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mHouse->GetLotNum() == 0x11)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(0x1a6);
            mStatus[goal] = 3;
            return 0x4c;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(0x2a);
            mStatus[index] = 3;
            return 0x4d;
        }
    }
    if (book)
        mStatus[GetUnlockIndex(kBook, 4)] = 3;
    return 0;
}
