#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/simulator/core/GoalUnlockInline.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

s16 GoalUnlock::CheckBook2()
{
    int book = 1;
    int page;
    s16 pageID = 0x15;
    s16 goalID;
    int goal;
    int index = GetUnlockIndex(kPage, pageID);
    if (mStatus[index] == 0) {
        mStatus[index] = 1;
        if (_globals.mHouse->GetLotNum() < 6) {
            UIAUDIO::Instance()->PlaySound(0xFC510AC7);
            return 0x21;
        }
    }
    if (mStatus[index] == 1) {
        page = 1;
        goalID = 0xd3;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 1) {
            if (_globals.mPlayerPerson) {
                Neighbor *neighbor = _globals.mPlayerPerson->mNeighbor;
                if (neighbor->CountRelationshipsOfType(6, false) - neighbor->CountRelationshipsOfType(6, true) > 0)
                    mStatus[goal] = 2;
            }
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x36;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x37;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            // Book 1's second page isn't used on a lone island: its plans open here.
            if (mStatus[GetUnlockIndex(kPage, 0xc)] == -1) {
                PlanManager::GetInstance()->UnlockGroupPlan(0x79, false);
                PlanManager::GetInstance()->UnlockGroupPlan(0x7a, false);
                PlanManager::GetInstance()->UnlockGroupPlan(0x7b, false);
                PlanManager::GetInstance()->UnlockGroupPlan(0x7c, false);
                PlanManager::GetInstance()->UnlockGroupPlan(0xc, false);
            }
            return 0x38;
        }
    }
    pageID++;
    index++;
    page = 1;
    if (mStatus[index] == 0) {
        if (mStatus[GetUnlockIndex(kGoal, 0x72)] == 3) {
            PlanManager::GetInstance()->UnlockGroupPlan(0x336, false);
            mStatus[index] = 1;
            return 0x25;
        }
        page = 0;
        book = 0;
    }
    if (mStatus[index] == 1) {
        goalID = 0xdd;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x23;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x27;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x28;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x29;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x2a;
        }
    }
    pageID++;
    index++;
    page = 1;
    if (mStatus[index] == 0) {
        if (IsCompleted(kMotive, 0x10)) {
            PlanManager::GetInstance()->UnlockGroupPlan(0x337, false);
            mStatus[index] = 1;
            return 0x2b;
        }
        page = 0;
        book = 0;
    }
    if (mStatus[index] == 1) {
        goalID = 0xe7;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x2c;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mHouse->GetLotNum() == 7)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            PlanManager::GetInstance()->UnlockGroupPlan(goalID, false);
            mStatus[goal] = 3;
        }
        if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x2e;
        }
    }
    if (book)
        mStatus[GetUnlockIndex(kBook, 2)] = 3;
    return 0;
}
