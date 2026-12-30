#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/GoalUnlockInline.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

s16 GoalUnlock::CheckBook1()
{
    int book = 1;
    int page;
    s16 pageID = 0xb;
    s16 goalID;
    int goal;
    int index = GetUnlockIndex(kPage, pageID);
    if (mStatus[index] == 0) {
        mStatus[index] = 1;
        if (Globs::pNeighborhood->GetNumberOfPeopleOnIslands() >= 2)
            mStatus[index + 1] = 1;
        mStatus[index + 2] = 1;
        if (_globals.mHouse->GetLotNum() < 2) {
            UIAUDIO::Instance()->PlaySound(0xFC510AC7);
            return 0x14;
        }
    }
    if (mStatus[index] == 1) {
        page = 1;
        goalID = 0x6f;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x16;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x18;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mHouse->GetLotNum() == 3)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x1e;
        }
        // BUG: nothing here clears `page` and `book`, so the page can close without this goal.
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x24;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x19;
        }
    }
    pageID++;
    index++;
    page = 1;
    if (mStatus[index] == 1) {
        goalID = 0x79;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 1) {
            if (_globals.mPlayerPerson && _globals.mPlayerPerson->mNeighbor->CountRelationshipsOfType(0, true) > 0)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x3a;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mPlayerPerson && _globals.mPlayerPerson->mNeighbor->CountRelationshipsOfType(6, true) > 0)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x3b;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mPlayerPerson && _globals.mPlayerPerson->mNeighbor->GetFamily()->CountMembers() >= 2)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x3c;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mPlayerPerson &&
                _globals.mPlayerPerson->mNeighbor->CountRelationshipsOfType(0, true) ==
                    Globs::pNeighborhood->GetNumberOfPeopleOnIslands() - 1)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x3d;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x3e;
        }
    }
    pageID++;
    index++;
    page = 1;
    if (mStatus[index] == 1) {
        goalID = 0x83;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x40;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x41;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x42;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x6d;
        }
    }
    if (book)
        mStatus[GetUnlockIndex(kBook, 1)] = 3;
    return 0;
}
