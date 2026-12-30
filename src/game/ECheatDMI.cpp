#include "game/ECheatDMI.h"
#include "common/StringFunctions.h"

#pragma implementation "game/ECheatDMI.h"

void ECheats::EnableCheats()
{
    HashIterator it;
    for (it = begin(); it != end(); ++it) {
        ECheatLookup *cheat = it;
        if (cheat->field_0x54) {
            ECheatDMI *item = new ECheatDMI(it);
            cheat->mMenuItem = item;
            CheatMenuParams::s_cheatMenuParams.Add(*cheat->mMenuItem);
        }
    }
}

void ECheats::DisableCheats()
{
    HashIterator it;
    for (it = begin(); it != end(); ++it) {
        ECheatLookup *cheat = it;
        if (cheat->field_0x54) {
            CheatMenuParams::s_cheatMenuParams.Remove(*cheat->mMenuItem);
            delete cheat->mMenuItem;
            cheat->mMenuItem = 0;
        }
    }
}

void ECheatDMI::GetDescription(char *out, int size)
{
    strncpy(out, mCheat->mName, size);
    out[size - 1] = 0;
}

CheatType ECheatDMI::GetType()
{
    return mCheat->mType;
}

void *ECheatDMI::GetVariable()
{
    return mCheat->mValue;
}

void CheatMenuParams::Add(EDebugMenuItem &item)
{
    item.field_0x0 = (int)mTail;
    if (mTail)
        mTail->field_0x4 = (int)&item;
    else
        mHead = &item;
    item.field_0x4 = 0;
    mTail = &item;
    mCount++;
}

void CheatMenuParams::Remove(EDebugMenuItem &item)
{
    if (mCount == 0)
        return;
    if (mHead == &item)
        mHead = (EDebugMenuItem *)item.field_0x4;
    else
        ((EDebugMenuItem *)item.field_0x0)->field_0x4 = item.field_0x4;
    if (mTail == &item)
        mTail = (EDebugMenuItem *)item.field_0x0;
    else
        ((EDebugMenuItem *)item.field_0x4)->field_0x0 = item.field_0x0;
    mCount--;
}
