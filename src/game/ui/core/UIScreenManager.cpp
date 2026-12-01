#include "game/ui/core/UIScreenManager.h"

bool UIScreenManager::IsScreenManaged(UIScreenID id)
{
    return FindRecordIndexByID(id) != -1;
}

bool UIScreenManager::AddScreen(UIScreenID id, int param)
{
    bool result = false;
    UIScreenRecord *record = 0;
    for (int i = 0; !record && i < 24; i++) {
        if (mRecords[i].mState == 0)
            record = &mRecords[i];
    }
    if (record) {
        record->mID = id;
        record->mParam = param;
        record->mState = 1;
        result = true;
    }
    return result;
}

int UIScreenManager::FindRecordIndexByID(UIScreenID id) const
{
    return FindRecordIndexByIDInline(id);
}

bool UIScreenManager::IsUIScreenUnloaded(UIScreenID id)
{
    bool result = false;
    if (FindRecordIndexByIDInline(id) == -1)
        result = true;
    return result;
}

bool UIScreenManager::IsUIScreenMarkedForUnloading(UIScreenID id)
{
    bool result = false;
    int index = FindRecordIndexByIDInline(id);
    if (index != -1) {
        UIScreenRecord *record = &mRecords[index];
        if (record)
            result = record->mState == 3;
    }
    return result;
}

void UIScreenManager::PopQueue(int index)
{
    for (int i = index; i < 7; i++)
        mQueue[i] = mQueue[i + 1];
    mQueue[7] = UISCREEN_NONE;
}
