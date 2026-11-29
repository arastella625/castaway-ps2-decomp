#include "game/simulator/objectdata/TreeTableQuickData.h"
#include "game/simulator/objectdata/TreeTableEntryQuickData.h"

// Wii: FindRes<const TreeTableEntry>, a binary search of the entries by resource ID (the
// entry's +0x14). Not written yet (0x1E6278).
template <class T>
T *FindRes(T *begin, T *end, int id);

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
