#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/simulator/core/GoalUnlockInline.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Lot.h"

s16 GoalUnlock::CheckBook6()
{
    int book = 1;
    int page = 1;
    s16 pageID = 0x3d;
    s16 goalID;
    int goal;
    int index = GetUnlockIndex(kPage, pageID);
    if (mStatus[index] == 0) {
        mStatus[index] = 1;
        UIAUDIO::Instance()->PlaySound(0xFC510AC7);
        return 0x5c;
    } else if (mStatus[index] == 1) {
        goalID = 0x263;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 1) {
            RoomManager *manager = GetRoomManager();
            u16 last = manager->GetMaxRoomId();
            for (u16 id = 1; id <= last; id++) {
                Room *room = manager->GetRoom(id);
                if (room && room->mEnclosed >= 3 && room->mRoofed >= 3) {
                    mStatus[goal] = 2;
                    break;
                }
            }
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x5d;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x5e;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x5f;
        }
    }
    pageID++;
    index++;
    page = 1;
    if (mStatus[index] == 0) {
        InventoryItems *inventory = InventoryItems::GetTribeInventoryOutOfLine();
        if (inventory) {
            if (inventory->GetTokenItemCount(6) > 0) {
                mStatus[index] = 1;
                return 0x60;
            }
            page = 0;
            book = 0;
        }
    }
    if (mStatus[index] == 1) {
        goalID = 0x26d;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 1) {
            RoomManager *manager = GetRoomManager();
            u16 last = manager->GetMaxRoomId();
            for (u16 id = 1; id <= last; id++) {
                Room *room = manager->GetRoom(id);
                if (room && room->mEnclosed >= 4 && room->mRoofed >= 3) {
                    mStatus[goal] = 2;
                    break;
                }
            }
        }
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x61;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x62;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x63;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        goalID++;
        goal++;
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x64;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
            return 0x65;
        }
    }
    pageID++;
    index++;
    page = 1;
    if (mStatus[index] == 0) {
        InventoryItems *inventory = InventoryItems::GetTribeInventoryOutOfLine();
        if (inventory) {
            if (IsCompleted(kGoal, 0x3f0)) {
                mStatus[index] = 1;
                return 0x66;
            }
            page = 0;
            book = 0;
        }
    }
    if (mStatus[index] == 1) {
        goalID = 0x277;
        goal = GetUnlockIndex(kGoal, goalID);
        if (mStatus[goal] == 2) {
            CompleteGoal(goalID);
            mStatus[goal] = 3;
            return 0x67;
        } else if (mStatus[goal] != 3) {
            page = 0;
            book = 0;
        }
        if (page) {
            CompleteGoal(pageID);
            mStatus[index] = 3;
        }
    }
    if (book)
        mStatus[GetUnlockIndex(kBook, 6)] = 3;
    return 0;
}
