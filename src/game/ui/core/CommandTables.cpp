#include "game/ui/core/UITables.h"

// The three command tables, the same code three times.

GetVariableCommandTable::GetVariableCommandTable()
{
    mHead = 0;
    mTail = 0;
    mFree = 0;
    MakeRecords(200);
}

GetVariableCommandTable::~GetVariableCommandTable()
{
    DeleteRecords();
}

int GetVariableCommandTable::InstallCommand(const char *name, Functor &functor)
{
    if (mFree) {
        for (Record *record = mHead; record != 0; record = record->mNext) {
            if (strcmp(record->mName, name) == 0)
                return 0;
        }
        AddRecord(name, functor);
        return 1;
    }
    return 0;
}

int GetVariableCommandTable::UnInstallAllCommands(Functor &functor)
{
    int found = 0;
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mFunctor == &functor) {
            RemoveRecord(record);
            found = 1;
        }
        record = next;
    }
    return found;
}

SetVariableCommandTable::SetVariableCommandTable()
{
    mHead = 0;
    mTail = 0;
    mFree = 0;
    MakeRecords(200);
}

SetVariableCommandTable::~SetVariableCommandTable()
{
    DeleteRecords();
}

int SetVariableCommandTable::InstallCommand(const char *name, Functor &functor)
{
    if (mFree) {
        for (Record *record = mHead; record != 0; record = record->mNext) {
            if (strcmp(record->mName, name) == 0)
                return 0;
        }
        AddRecord(name, functor);
        return 1;
    }
    return 0;
}

int SetVariableCommandTable::UnInstallAllCommands(Functor &functor)
{
    int found = 0;
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mFunctor == &functor) {
            RemoveRecord(record);
            found = 1;
        }
        record = next;
    }
    return found;
}

int SetVariableCommandTable::UnInstallCommand(const char *name)
{
    for (Record *record = mHead; record != 0; record = record->mNext) {
        if (record->mName == name || strcmp(record->mName, name) == 0) {
            RemoveRecord(record);
            return 1;
        }
    }
    return 0;
}

GetLocalizableCommandTable::GetLocalizableCommandTable()
{
    mHead = 0;
    mTail = 0;
    mFree = 0;
    MakeRecords(300);
}

GetLocalizableCommandTable::~GetLocalizableCommandTable()
{
    DeleteRecords();
}

int GetLocalizableCommandTable::InstallCommand(const char *name, Functor &functor)
{
    if (mFree) {
        for (Record *record = mHead; record != 0; record = record->mNext) {
            if (strcmp(record->mName, name) == 0)
                return 0;
        }
        AddRecord(name, functor);
        return 1;
    }
    return 0;
}

int GetLocalizableCommandTable::UnInstallAllCommands(Functor &functor)
{
    int found = 0;
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mFunctor == &functor) {
            RemoveRecord(record);
            found = 1;
        }
        record = next;
    }
    return found;
}

// The command found moves to the front of the list, so the next search for it is short.
u16 *GetLocalizableCommandTable::ExecuteCommand(const char *key, const char *name)
{
    for (Record *node = mHead; node != 0; node = node->mNext) {
        if (strcmp(node->mName, key) == 0) {
            MoveToFront(node);
            return (*node->mFunctor)(name);
        }
    }
    strstr(key, "_exists");
    return 0;
}
