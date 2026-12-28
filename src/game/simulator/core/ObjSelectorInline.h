#ifndef GAME_SIMULATOR_CORE_OBJSELECTORINLINE_H
#define GAME_SIMULATOR_CORE_OBJSELECTORINLINE_H

#include "game/simulator/core/AnimTable.h"
#include "game/simulator/core/ObjSelector.h"

inline AnimTable *ObjSelector::GetAnimTable(int index)
{
    if (mAnimTables[index] == 0) {
        s16 id = 0x81 + index;
        mAnimTables[index] = AnimTable::CreateInstance();
        if (mAnimTables[index]->Load(mNamespaceID, id)) {
            AnimTable::DestroyInstanceOutOfLine(mAnimTables[index]);
            mAnimTables[index] = 0;
        }
    }
    return mAnimTables[index];
}

inline AnimTable *ObjSelector::GetSemiAnimTable(int index)
{
    if (field_0x60[index] == 0 && mSemiNamespaceID != 0xffffffff) {
        s16 id = 0x81 + index;
        field_0x60[index] = AnimTable::CreateInstance();
        if (field_0x60[index]->Load(mSemiNamespaceID, id)) {
            AnimTable::DestroyInstanceOutOfLine(field_0x60[index]);
            field_0x60[index] = 0;
        }
    }
    return field_0x60[index];
}

#endif
