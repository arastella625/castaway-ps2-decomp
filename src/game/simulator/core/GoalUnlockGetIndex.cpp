#include "game/simulator/core/GoalUnlock.h"

// Wii: GetUnlockIndex. The ID's decimal digits are the book, the page and the goal, each from
// 1; an ID of 1000 or more is a goal outside the books, and motives are packed eight to a byte.
int GoalUnlock::GetUnlockIndex(UnlockType type, s16 unlockID)
{
    int id = unlockID;
    switch (type) {
    case 0:
        if (id < 1 || id > 6)
            return -1;
        return id - 1;
    case 1: {
        int book = id / 10;
        int page = id % 10;
        if (book < 1 || book > 6)
            return -1;
        if (page < 1 || page > 3)
            return -1;
        return 6 + (book - 1) * 3 + (page - 1);
    }
    case 2: {
        if (id >= 1000)
            return id - 0x380;
        int book = id / 100;
        int page = id % 100 / 10;
        int goal = id % 10;
        if (book < 1 || book > 6)
            return -1;
        if (page < 1 || page > 3)
            return -1;
        if (goal < 1 || goal > 4)
            return -1;
        int start = (page - 1) * 4 + 0x18;
        int index = goal - 1;
        return (book - 1) * 12 + start + index;
    }
    case 4:
        return 0x60 + id / 8;
    }
    return -1;
}
