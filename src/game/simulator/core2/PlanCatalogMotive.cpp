#include "game/simulator/core/Plan.h"

// Wii core2. The catalog motive's number, mapped to the one the catalog shows; 0 past the end.
int Plan::GetCatalogMotive(int index) const
{
    if (index < mCatalogMotive.size()) {
        switch (mCatalogMotive[index]) {
        case 5:
            return 4;
        case 6:
            return 1;
        case 7:
            return 0;
        case 8:
            return 2;
        case 9:
            return 3;
        case 13:
            return 6;
        case 14:
            return 0x11;
        case 15: // in the game's table, as the default
        default:
            return 5;
        }
    }
    return 0;
}
