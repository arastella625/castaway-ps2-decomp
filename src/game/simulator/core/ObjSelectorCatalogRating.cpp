#include "game/simulator/core/ObjSelector.h"

// The definition's word 0x59; the names are ours.
struct CatalogFlags {
    u16 mFlag0 : 1;
    u16 mFlag1 : 1;
    u16 mFlag2 : 1;
    u16 mFlag3 : 1;
    u16 mFlag4 : 1;
    u16 mFlag5 : 1;
    u16 mFlag6 : 1;
};

static inline const CatalogFlags *GetFlags(const s16 *definition)
{
    return (const CatalogFlags *)&definition[0x59];
}

// Wii's name. A number of the catalog entry for the build and buy menus: the ratings from the
// definition's words 0x52 to 0x58, the flags in word 0x59, or words 0x20 and 0x21. The Wii has 7
// and 9 the other way about.
int ObjSelector::GetCatalogRating(int which)
{
    switch (which) {
    case 0:
        return mDefinition[0x52];
    case 1:
        return mDefinition[0x53];
    case 2:
        return mDefinition[0x54];
    case 3:
        return mDefinition[0x55];
    case 4:
        return mDefinition[0x56];
    case 5:
        return mDefinition[0x57];
    case 6:
    case 16:
        return mDefinition[0x58];
    case 14:
    case 17:
        return mDefinition[0x20];
    case 15:
        return mDefinition[0x21];
    case 7:
        return GetFlags(mDefinition)->mFlag0;
    case 8:
        return GetFlags(mDefinition)->mFlag1;
    case 9:
        return GetFlags(mDefinition)->mFlag2;
    case 10:
        return GetFlags(mDefinition)->mFlag3;
    case 11:
        return GetFlags(mDefinition)->mFlag4;
    case 12:
        return GetFlags(mDefinition)->mFlag5;
    case 13:
        return GetFlags(mDefinition)->mFlag6;
    }
    return 0;
}
