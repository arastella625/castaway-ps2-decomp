#include "game/cas/CasUtils.h"
#include "game/QuickdataTable.h"

// The out-of-line copies of the three inlines in CasUtils.h; ClothingItem's inlines call them.
// Each is the inline body again: compiled through a wrapper, the compiler merges the byte
// truncations of the returns into one at the end, where the game truncates on each path.

// Parked rounds 4 to 6 (3 of 26 words: the game tests GetTable's result in v0 and reads the
// rows through a copy in v1); the copy is GetTableOut's out-parameter.
const CasSimTypeInfo *CasUtils::GetBodyPartTypeInfoTable()
{
    const ERQTable *table;
    GetTableOut(GetQuickdata(), "Sim::BodyPartTypeInfoTableTSC6", &table);
    if (table == 0 || table->count == 0)
        return 0;
    return (const CasSimTypeInfo *)table->rows;
}

u8 CasUtils::GetBodyPartIndex(Character::eBodyPart part)
{
    int index = part - 0x1a;
    if (index >= 0 && index < 15)
        return index;
    if (part >= 0 && part <= 0x19)
        return GetS2CEquivalentBodyPart(part) - 0x1a;
    return 14;
}

u8 CasUtils::GetBodyPartDBIndex(Character::eBodyPart part)
{
    int index = part - 0x1a;
    if (index >= 0 && index < 13)
        return index;
    if (part >= 0 && part <= 0x19) {
        Character::eBodyPart converted = GetS2CEquivalentBodyPart(part);
        index = converted - 0x1a;
        if (index >= 0 && index < 13)
            return index;
        part = converted;
    }
    if (part == 0x27)
        return 4;
    return 0x7f;
}

// The sex's row of the parts table holds one list of clothing sets per body part database
// index; the set is one entry of that list. The list's address is computed twice, once for
// each inlined VECTOR call, as the game does.
Sim::BodyPartGeometryTSC6 *CasUtils::GetClothingSetData(int male, Character::eBodyPart part,
                                                        u8 setIndex)
{
    u8 dbIndex = GetBodyPartDBIndex(part);
    if (dbIndex == 0x7f)
        return 0;
    const CasSimTextureInfo *body = GetBodyData(male);
    if (body == 0)
        return 0;
    if (setIndex >= body->parts[dbIndex].size())
        return 0;
    return &body->parts[dbIndex][setIndex];
}

// The Wii builds the string in the return slot. PS2 builds a local, so the copy constructor
// copies it out and the destructor frees it; the source is the same either way.
EString CasUtils::GetArchetypeCostumeName(Sim::eArchetype archetype)
{
    EString name("");
    switch (archetype) {
    case Sim::ARCHETYPE_RANGER:
        name = "ranger";
        break;
    case Sim::ARCHETYPE_TEACHER:
        name = "teacher";
        break;
    case Sim::ARCHETYPE_MECHANIC:
        name = "mechanic";
        break;
    case Sim::ARCHETYPE_EXEC:
        name = "exec";
        break;
    case Sim::ARCHETYPE_CHEF:
        name = "chef";
        break;
    case Sim::ARCHETYPE_MUSICIAN:
        name = "musician";
        break;
    case Sim::ARCHETYPE_DOCTOR:
        name = "doctor";
        break;
    }
    return name;
}

// The game masks the location to a byte where it indexes; the cast gives that.
u8 CasUtils::GetNumTattooTextures(bool male, Sim::eTattooLocation location)
{
    const CasSimTextureInfo *body = GetBodyData(male);
    u8 count = 0;
    if (body)
        count = body->tattooTextures[(u8)location].size();
    return count;
}

bool CasUtils::UseArchetype()
{
    return UseArchetypeInline();
}

// The picker icon's texture for one tattoo, or an empty string past the end of the list.
EString CasUtils::GetTattooIconTextureName(bool male, Sim::eTattooLocation location, u8 index)
{
    EString name;
    const CasSimTextureInfo *body = GetBodyData(male);
    if (index >= (u8)body->tattooTextures[(u8)location].size())
        return name;
    const CasSimTypeInfo *types = GetBodyPartTypeInfoTableInline();
    if (types == 0)
        return name;
    name.Format("%s_tt_%s_%s_1%s", male ? types->typeCodes[0] : types->typeCodes[1],
                body->tattooTextures[(u8)location][index].name,
                types->bodyPartTypes[15].modelCodes[0].styles[(u8)location].code, "_ICON");
    return name;
}
