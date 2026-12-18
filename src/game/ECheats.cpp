#include "game/ECheats.h"

// Wii: HashList::clear, then the count at +0x100 cleared.
void ECheats::EmptyLookupList()
{
    for (int i = 0; i < 64; i++)
        resetHash(i);
    field_0x100 = 0;
}
