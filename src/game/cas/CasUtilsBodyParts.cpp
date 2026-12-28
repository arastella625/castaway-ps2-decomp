// CasUtils' body part names and numbers.

#include "game/cas/CasUtils.h"

#include "common/StringFunctions.h"
#include "game/simulator/core/InventoryItems.h"

extern "C" int strnicmp(const char *a, const char *b, unsigned int count); // 0x47DF90

// The Sims 2's body parts (0 to 0x19) as Castaway's. The unused part for those it dropped.
Character::eBodyPart CasUtils::GetS2CEquivalentBodyPart(Character::eBodyPart part)
{
    switch ((u32)part) {
    case 0:
        return (Character::eBodyPart)0x1d;
    case 1:
        return (Character::eBodyPart)0x1a;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        return (Character::eBodyPart)0x1c;
    case 7:
        return (Character::eBodyPart)0x1e;
    case 8:
        return (Character::eBodyPart)0x27;
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        return (Character::eBodyPart)0x28;
    case 15:
        return (Character::eBodyPart)0x1f;
    case 16:
        return (Character::eBodyPart)0x20;
    case 17:
        return (Character::eBodyPart)0x28;
    case 18:
        return (Character::eBodyPart)0x1b;
    case 19:
        return (Character::eBodyPart)0x21;
    case 20:
        return (Character::eBodyPart)0x22;
    case 21:
        return (Character::eBodyPart)0x23;
    case 22:
        return (Character::eBodyPart)0x24;
    case 23:
    case 24:
    case 25:
        return (Character::eBodyPart)0x28;
    }
    return (Character::eBodyPart)0x28;
}

#ifdef NON_MATCHING
// 19 of 50 words differ; one shape tried.
const char *CasUtils::GetBodyPartName(Character::eBodyPart part)
{
    const CasSimTypeInfo *info = GetBodyPartTypeInfoTableInline();
    if (info)
        return info->bodyPartTypes[GetBodyPartIndexInline(part)].name;
    return "";
}
#endif

Character::eBodyPart CasUtils::GetBodyPartByName(const char *name)
{
    const CasSimTypeInfo *info = GetBodyPartTypeInfoTableInline();
    if (info) {
        for (int i = 0; i < (int)info->bodyPartTypes.size(); i++) {
            if (strnicmp(name, info->bodyPartTypes[i].name, 0x40) == 0)
                return (Character::eBodyPart)(i + 0x1a);
        }
    }
    return (Character::eBodyPart)0x28;
}

u8 CasUtils::GetClothingSetIndexByName(bool a, Character::eBodyPart part, const char *name)
{
    u8 dbIndex = GetBodyPartDBIndexInline(part);
    if (dbIndex == 0x7f)
        return 0;
    const CasSimTextureInfo *body = GetBodyData(a);
    if (!body)
        return 0;
    for (int i = 0; i < (int)body->parts[dbIndex].size(); i++) {
        if (strnicmp(body->parts[dbIndex][i].name, name, 0x80) == 0)
            return i;
    }
    return 0;
}

#ifdef NON_MATCHING
// 31 of 60 words differ; one shape tried.
// The family's things while a ready-made Sim is picked, else those of the Sim being dressed.
InventoryItems *CasUtils::GetCASInventory()
{
    if (UseArchetypeInline())
        return InventoryItems::GetInitialFamilyInventory();
    s16 id = GetCASNeighborID();
    if (id <= 0)
        return InventoryItems::GetInitialFamilyInventory();
    InventoryItems *items = InventoryItems::GetInventoryByNeighborID(id);
    if (!items)
        items = InventoryItems::GetInitialFamilyInventory();
    return items;
}
#endif
