#include "game/simulator/core/InventoryItems.h"

// In a file of its own for its jump table.
// The tokens a tool of a kind can be, for the level it is at.
void InventoryItems::ResolveToolToToken(s16 tool, s16 level, s16 &first, s16 &last) const
{
    switch (tool) {
    case 1:
        first = level + 0xf;
        last = 0x13;
        break;
    case 2:
        first = level + 0x11;
        last = 0x13;
        break;
    case 3:
        first = level + 4;
        last = 7;
        break;
    case 4:
        first = level + 0xd;
        last = 0xf;
        break;
    case 5:
        first = level + 7;
        last = 9;
        break;
    case 6:
        first = level + 0xb;
        last = 0xd;
        break;
    case 7:
        first = level + 9;
        last = 0xb;
        break;
    case 8:
        first = level + 0x14;
        last = 0x16;
        break;
    case 9:
        first = 2;
        last = 2;
        break;
    case 10:
        first = 3;
        last = 3;
        break;
    case 11:
        first = 0x13;
        last = 0x13;
        break;
    case 12:
        first = 0x16;
        last = 0x18;
        break;
    case 13:
        first = 1;
        last = 1;
        break;
    case 15:
        first = 0xa0;
        last = 0xa0;
        break;
    case 16:
        first = 0x19;
        last = 0x19;
        break;
    case 0:
    default:
        first = 0;
        last = 0;
        break;
    }
}
