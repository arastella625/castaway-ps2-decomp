#include "game/simulator/core/ObjSelectorInline.h"

// Wii's name. Table 5 is for social clips, so kind 5, the boar, has table 7.
static inline int GetNewAnimTableIndex(PersistentData::tSimType type)
{
    switch ((int)type) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        return type;
    case 5:
        return 7;
    }
    return 0;
}

AnimTable *ObjSelector::GetAnimTableForSimType(PersistentData::tSimType type)
{
    int index = GetNewAnimTableIndex(type);
    return GetAnimTable(index);
}

AnimTable *ObjSelector::GetSemiAnimTableForSimType(PersistentData::tSimType type)
{
    int index = GetNewAnimTableIndex(type);
    return GetSemiAnimTable(index);
}
