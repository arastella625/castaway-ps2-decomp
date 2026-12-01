#include "game/simulator/objectdata/TreeTableQuickData.h"
#include "game/simulator/objectdata/TreeTableEntryQuickData.h"
#include "game/simulator/core2/ResFileData.h"

// Wii: TreeTable::GetIndexOfResource, through the entries' begin and end.
int TreeTable::GetIndexOfResource(s16 id) const
{
    const TreeTableEntry *found = FindRes<const TreeTableEntry>(begin(), end(), id);
    return found ? found - begin() : -1;
}

// Wii: TreeTable::GetIndexByTreeID, the first entry with this check and action tree.
int TreeTable::GetIndexByTreeID(s16 tree, s16 index) const
{
    int count = CountEntries();
    for (s16 i = 0; i < count; i++) {
        const TreeTableEntry &entry = mEntries[i];
        if (entry.field_0x0 == tree && entry.field_0x2 == index)
            return i;
    }
    return -1;
}

// Wii: TreeTable::GetIndexOfNthOrderedEntry: the nth entry holds the index of the nth in order.
int TreeTable::GetIndexOfNthOrderedEntry(int n) const
{
    int count = CountEntries();
    if (n >= 0 && n < count)
        return (*this)[n].field_0x1a;
    return -1;
}

// Wii: TreeTable::GetNthEntry, null outside the table.
const TreeTableEntry *TreeTable::GetNthEntry(int n) const
{
    if (n >= 0 && n < CountEntries())
        return &(*this)[n];
    return 0;
}
