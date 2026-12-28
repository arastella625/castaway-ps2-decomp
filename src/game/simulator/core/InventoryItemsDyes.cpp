#include "game/simulator/core/Inventory.h"

// GetDyeTokenID, inlined.
static inline s16 DyeTokenID(int color)
{
    switch (color) {
    case 1:
        return 0x71;
    case 2:
        return 0;
    case 3:
        return 0x72;
    case 4:
        return 0x73;
    case 5:
        return 0x74;
    case 6:
        return 0x75;
    case 7:
        return 0x76;
    case 8:
        return 0x77;
    }
    return 0;
}

// Colours count from 1; the first entry stays 0.
void InventoryItems::GetDyesInInventory(s16 *counts)
{
    for (int i = 0; i < 9; i++)
        counts[i] = 0;
    for (int color = 1; color < 9; color++)
        counts[color] = GetTokenItemCountInline(DyeTokenID(color));
}
