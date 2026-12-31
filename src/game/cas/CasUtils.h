#ifndef GAME_CAS_CASUTILS_H
#define GAME_CAS_CASUTILS_H

#include "game/simulator/core/Plan.h"
#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "game/QuickdataTable.h"
#include "common/EResourceManager.h"
#include "common/types.h"
#include "game/cas/CasSimDescription.h"
#include "game/UIDB.h"
#include "game/GameData.h" // _gd

// The function at 0x3D9930. Ghidra's name list calls it EChecksum::ComputeSymbol; the
// parameter types are read from its callers.
class EChecksum {
public:
    static u32 ComputeSymbol(const char *suffix, u32 id);
    static u32 Compute(const void *data, int size); // 0x3D9878
    static u32 Compute(const char *text);           // 0x3D98D0

    static u32 m_table[256]; // 0x49F8D8
};



namespace Sim {

// Wii: Sim::CostumesTSC6, one row of the costume table. Each list holds one clothing set
// name per body part database index; an empty name means the costume leaves that part alone.
struct CostumesTSC6 {
    u32 field_0x0;                 // 0x00
    VECTOR<char *> flagSetNames;   // 0x04  used when the caller's bool is true
    VECTOR<char *> flagClearNames; // 0x08
};

}  // namespace Sim

// The tattoo a new sim starts with at each location: [location][flag 0 clear]. The eight
// bytes at 0x4A9950, all zero. The name is ours.
extern const u8 gDefaultTattooIndices[Sim::TATTOO_LOCATION_COUNT][2];

// Wii: zodiacPersonalityValues, five values per star sign. A new sim gets the first row.
extern u8 zodiacPersonalityValues[][PERSONALITY_COUNT];

// Wraps an index at both ends: below 0 gives the last one, past the last gives 0. A macro, because
// CasSimDescription::GetAdjacentIndex only matches with the expression written in place.
#define WRAP_INDEX(index, last) ((index) < 0 ? (last) : ((index) > (last) ? 0 : (index)))

// Static helpers. Only the functions the decompiled code uses are declared so far.
class CasUtils {
public:
    static Character::eBodyPart GetS2CEquivalentBodyPart(Character::eBodyPart part);
    static class InventoryItems *GetCASInventory(); // 0x12A4B0
    static u8 GetClothingSetIndexByName(bool a, Character::eBodyPart part, const char *name);
    static const char *GetBodyPartName(Character::eBodyPart part);
    static Character::eBodyPart GetBodyPartByName(const char *name);

    // Inlined on PS2. The quickdata is loaded on first use (0x2A2AF469 is its resource id).
    static ERQuickdata *GetQuickdata()
    {
        ERQuickdata *data = _globals.casQuickdata;
        if (data == 0)
            data = _quickdataman.AddRef(0x2A2AF469, 0, 0);
        return data;
    }

    // The first row of the table, or null when it has none. The game has this inlined and as
    // a function (0x143B20, called by ClothingItem::GetBodyPartTypeInfo), so the inline body
    // has its own name; the function is in CasUtils.cpp.
    static const CasSimTypeInfo *GetBodyPartTypeInfoTable();
    static const CasSimTypeInfo *GetBodyPartTypeInfoTableInline()
    {
        const ERQTable *table;
        GetTableOut(GetQuickdata(), "Sim::BodyPartTypeInfoTableTSC6", &table);
        if (table == 0 || table->count == 0)
            return 0;
        return (const CasSimTypeInfo *)table->rows;
    }

    // Also inlined on PS2.
    static const Sim::CostumesTSC6 *GetCostumeData(const char *name)
    {
        ERQuickdata *data = GetQuickdata();
        return (const Sim::CostumesTSC6 *)data->GetRow(data->GetTable("Sim::CostumesTSC6"), name);
    }

    // Also inlined on PS2. Turns a stored texture id into the one to use now: when the
    // game-state switch is set, or the caller asks, a non-zero id is rehashed with "_GAME".
    // The name form, also inlined on PS2; defined where it is used (CasSimDescription.cpp),
    // because it needs EString and EResourceManager.
    static inline u32 GetGameStateTextureID(const char *name, bool a);
    static u32 GetGameStateTextureID(u32 id, bool a)
    {
        if (_globals.useGameStateTextures) {
            if (id != 0)
                return EChecksum::ComputeSymbol("_GAME", id);
        } else if (id != 0 && a) {
            return EChecksum::ComputeSymbol("_GAME", id);
        }
        return id;
    }

    // True in the Create-a-Sim modes that pick a ready-made archetype. Inlined into its
    // callers, and also a function.
    static bool UseArchetype(); // 0x143C58
    static bool UseArchetypeInline()
    {
        bool use = false;
        if (_gd.mCAFTarget != 0 || _gd.field_0x48 != 0) {
            switch (UIDB::UIDBGetInt("CAS_mode")) {
            case 0:
            case 6:
            case 7:
            case 8:
            case 9:
                use = true;
                break;
            }
        }
        return use;
    }

    // Also inlined on PS2.
    static s16 GetCASNeighborID()
    {
        int id = 0;
        if (_gd.mCAFTarget != 0 || _gd.field_0x48 != 0)
            id = UIDB::UIDBGetInt("CAS_neighborID");
        return id;
    }

    // Inlined into its callers, and also a function (0x143B90) for ClothingItem's inlines.
    static u8 GetBodyPartIndex(Character::eBodyPart part);
    static u8 GetBodyPartIndexInline(Character::eBodyPart part)
    {
        int index = part - 0x1a;
        if (index >= 0 && index < 15)
            return index;
        if (part >= 0 && part <= 0x19)
            return GetS2CEquivalentBodyPart(part) - 0x1a;
        return 14;
    }

    // 0x27 is the sleeves, which share the torso's database index; 0x7f means the part has
    // none. Inlined into its callers, and also a function (0x143BD8) for GetClothingSetData.
    static u8 GetBodyPartDBIndex(Character::eBodyPart part);
    static u8 GetBodyPartDBIndexInline(Character::eBodyPart part)
    {
        int index = part - 0x1a;
        if (index >= 0 && index < 13)
            return index;
        if (part >= 0 && part <= 0x19) {
            Character::eBodyPart converted = GetS2CEquivalentBodyPart(part);
            int convertedIndex = converted - 0x1a;
            if (convertedIndex >= 0 && convertedIndex < 13)
                return convertedIndex;
            part = converted;
        }
        if (part == 0x27)
            return 4;
        return 0x7f;
    }

    // Wii: GetBodyData. The "Sim::SimPartsTSC6" row for one sex. The PS2 build inlines it
    // into GetClothingSetData, and takes the flag as a word.
    static const CasSimTextureInfo *GetBodyData(int male)
    {
        ERQuickdata *data = GetQuickdata();
        const ERQTable *table = data->GetTable("Sim::SimPartsTSC6");
        return (const CasSimTextureInfo *)data->GetRow(table, male ? "male" : "female");
    }
    // Wii's name: how many textures a tattoo location has for one sex.
    static u8 GetNumTattooTextures(bool male, Sim::eTattooLocation location); // 0x12A1E8
    static EString GetTattooIconTextureName(bool male, Sim::eTattooLocation location,
                                            u8 index); // 0x12A2A8
    // One clothing set of one body part, or null. 0x129D30.
    static Sim::BodyPartGeometryTSC6 *GetClothingSetData(int male, Character::eBodyPart part,
                                                         u8 setIndex);
    // The costume an archetype wears, or an empty string. 0x12A590.
    static EString GetArchetypeCostumeName(Sim::eArchetype archetype);

    // Also inlined on PS2.
    static u32 GetNoneIconTextureID()
    {
        char buffer[128];
        Snprintf(buffer, 128, "%s%s", "none", "_ICON");
        return EResourceManager::CalcId(buffer, true);
    }

    // Also inlined on PS2.
    static u8 CalculateClothingSetIndexInfoFlags(Character::eBodyPart part, bool male,
                                                 u8 setIndex, ClothingItem *item)
    {
        u8 flags = 0;
        if (part >= 0x1a) {
            if (part < 0x1d) {
                flags |= 1;
            } else if (part < 0x28 && item != 0) {
                const Sim::BodyPartGeometryTSC6 *data = GetClothingSetData(male, part, setIndex);
                if (data != 0 && (data->flags & 0x8000) != 0)
                    flags |= 1;
            }
        }
        return flags;
    }
};

// The two branches build the same name; PS2 merges them into one block.
inline u32 CasUtils::GetGameStateTextureID(const char *name, bool a)
{
    if (_globals.useGameStateTextures) {
        EString full;
        full.Format("%s%s", name, "_GAME");
        u32 id = EResourceManager::CalcId(full.c_str(), true);
        return id;
    } else if (a) {
        EString full;
        full.Format("%s%s", name, "_GAME");
        u32 id = EResourceManager::CalcId(full.c_str(), true);
        return id;
    }
    return EResourceManager::CalcId(name, true);
}

#endif
