#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/simulator/core/GoalUnlockInline.h"

s16 GoalUnlock::CheckBook3()
{
    int book = 1;
    int page = 1;
    s16 pageID = 0x1f;
    s16 goalID;
    int goal;
    int index = GetUnlockIndex(kPage, pageID);
    if (mStatus[index] == 0) {
        mStatus[index] = 1;
        if (_globals.mHouse->GetLotNum() < 8) {
            UIAUDIO::Instance()->PlaySound(0xFC510AC7);
            return 0x2f;
        }
    }
    if (mStatus[index] == 1) {
        goalID = 0x137;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 1) {
            if (_globals.mHouse->GetLotNum() == 8)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x30;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mHouse->GetLotNum() == 9)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x31;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mHouse->GetLotNum() == 0xb)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            bool opened = PlanManager::GetInstance()->UnlockGroupPlan(goalID, false);
            opened &= PlanManager::GetInstance()->UnlockPlan(0x1e, false, false);
            opened &= PlanManager::GetInstance()->UnlockPlan(0x1b, false, false);
            if (!opened)
                UIAUDIO::Instance()->PlaySound(0xF72F0A3C);
            mStatus[goal] = 3;
            return 0x32;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mHouse->GetLotNum() == 0xe)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x33;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x34;
        }
    }
    pageID++;
    index++;
    page = 1;
    if (mStatus[index] == 0)
        mStatus[index] = 1;
    if (mStatus[index] == 1) {
        goalID = 0x141;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x6f;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x70;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x71;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x79;
        }
    }
    if (book)
        mStatus[GetUnlockIndex(kBook, 3)] = 3;
    return 0;
}
