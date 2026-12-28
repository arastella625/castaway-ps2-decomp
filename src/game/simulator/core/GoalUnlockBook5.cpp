#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/simulator/core/GoalUnlockInline.h"
#include "game/simulator/core2/cXPerson.h"

s16 GoalUnlock::CheckBook5()
{
    int book = 1;
    int page = 1;
    s16 pageID = 0x33;
    s16 goalID;
    int goal;
    int index = GetUnlockIndex(kPage, pageID);
    if (mStatus[index] == 0) {
        mStatus[index] = 1;
        if (_globals.mHouse->GetLotNum() < 18) {
            UIAUDIO::Instance()->PlaySound(0xFC510AC7);
            return 0x4e;
        }
    }
    if (mStatus[index] == 1) {
        goalID = 0x1ff;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x4f;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mHouse->GetLotNum() == 0x16)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x50;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mHouse->GetLotNum() == 0x15)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x51;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 1) {
            if (_globals.mHouse->GetLotNum() == 0x1a)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x52;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x53;
        }
    }
    pageID++;
    index++;
    page = 1;
    if (mStatus[index] == 0 && _globals.mPlayerPerson) {
        if (_globals.mHouse->GetLotNum() == 0x15 || _globals.mHouse->GetLotNum() == 0x18 ||
            IsCompleted(kMotive, 0x14) || IsCompleted(kMotive, 0x15) || IsCompleted(kMotive, 0x16) ||
            IsCompleted(kMotive, 0x17)) {
            mStatus[index] = 1;
            return 0x54;
        }
        page = 0;
        book = 0;
    }
    if (mStatus[index] == 1) {
        goalID = 0x209;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 1) {
            if (IsCompleted(kMotive, 0x14) && IsCompleted(kMotive, 0x15) && IsCompleted(kMotive, 0x16) &&
                IsCompleted(kMotive, 0x17))
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x55;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            GrantUnlock(kGoal, 0x3f7);
            return 0x56;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x57;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x58;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x59;
        }
    }
    pageID++;
    index++;
    page = 1;
    if (mStatus[index] == 0) {
        if (_globals.mHouse->GetLotNum() == 0x10) {
            mStatus[index] = 1;
            CompleteGoal(0x355);
            return 0x5a;
        }
        page = 0;
        book = 0;
    }
    if (mStatus[index] == 1) {
        goalID = 0x213;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 1) {
            if (_globals.mHouse->GetLotNum() == 0x10 && _globals.mPlayerPerson &&
                _globals.mPlayerPerson->GetMotive(0xf) >= 75.0f)
                mStatus[goal] = 2;
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x72;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x5b;
        }
    }
    if (book)
        mStatus[GetUnlockIndex(kBook, 5)] = 3;
    return 0;
}
