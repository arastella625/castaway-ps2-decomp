#include "engine/utility/EController.h"
#include "common/StringFunctions.h"

int EBtnToCmdAssoc::CompareControllerCommandToKey(const void *a, const void *b)
{
    u32 cmd = *(const u32 *)a;
    u32 key = *(const u32 *)b;
    if (cmd < key)
        return -1;
    return cmd > key;
}

// Inserts the filter above every filter of a higher priority. The name is for debugging and
// unused.
// The last handle AddFilter gave out. Wii: AddFilter's static local lastfilterId; here a global
// with our name, so the rebuild can place it (as MODTarget does).
extern u32 gControllerLastFilterId; // 0x4A4198

u32 EController::AddFilter(u32 buttonMask, const char *name, int priority)
{
    mData->Clear(mKeepHeld);
    if (mNumFilters < 31) {
        int i = mNumFilters;
        // Through a local: incrementing the static in place keeps its address in a register.
        u32 id = ++gControllerLastFilterId;
        while (priority < mFilters[i].mPriority && i >= 0) {
            mFilters[i + 1] = mFilters[i];
            i--;
        }
        mFilters[i + 1].mId = id;
        mFilters[i + 1].mButtonMask = buttonMask;
        mFilters[i + 1].mPriority = priority;
        mNumFilters++;
        return id;
    }
    return 0;
}

void EController::RemoveFilter(u32 handle)
{
    mData->Clear(mKeepHeld);
    int i = GetFilterIndex(handle);
    if (i >= 0) {
        for (; i < mNumFilters; i++)
            mFilters[i] = mFilters[i + 1];
        mFilters[i].mId = 0;
        mFilters[i].mButtonMask = 0;
        mFilters[i].mPriority = 0;
        mNumFilters--;
    }
}

void EController::AddCmdToFilter(u32 handle, u32 cmd)
{
    AddBtnToFilter(handle, GetCmdButtonMask(cmd));
}

void EController::RemoveCmdFromFilter(u32 handle, u32 cmd)
{
    RemoveBtnFromFilter(handle, GetCmdButtonMask(cmd));
}

void EController::AddBtnToFilter(u32 handle, u32 buttons)
{
    int i = GetFilterIndex(handle);
    if (i >= 0)
        mFilters[i].mButtonMask |= buttons;
}

void EController::RemoveBtnFromFilter(u32 handle, u32 buttons)
{
    int i = GetFilterIndex(handle);
    if (i >= 0)
        mFilters[i].mButtonMask &= ~buttons;
}

// Every button any entry for the command uses: bsearch finds one entry, then the walk goes
// back to the first and ORs forward.
u32 EController::GetCmdButtonMask(u32 cmd)
{
    u32 mask = 0;
    u32 key = cmd;
    EBtnToCmdAssoc *entry;
    if (cmd) {
        entry = (EBtnToCmdAssoc *)bsearch(&key, mCmdTable, mCmdTableSize, sizeof(EBtnToCmdAssoc),
                                          EBtnToCmdAssoc::CompareControllerCommandToKey);
        if (entry) {
            while (entry != mCmdTable && entry[-1].mCmd == key)
                entry--;
        }
    } else {
        entry = 0;
    }
    while (entry && entry->mCmd == cmd) {
        mask |= entry->mButtons;
        entry++;
    }
    return mask;
}

// Searches from the top, starting one past the last filter as the Wii does.
int EController::GetFilterIndex(u32 handle)
{
    if (handle) {
        for (int i = mNumFilters; i >= 0; i--) {
            if (mFilters[i].mId == handle)
                return i;
        }
    }
    return -1;
}
