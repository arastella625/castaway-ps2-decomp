// EGlobal's members and the free helpers beside them in the Wii's game/unity. The class is
// declared in common/EGlobal.h.
#include "common/EGlobal.h"
#include "common/ERQuickdata.h"
#include "game/QuickdataTable.h"
#include "common/StringFunctions.h"
#include "common/Vector.h"
#include "engine/manager/EDatasetManager.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core2/ResFileData.h"
#include "game/NewUIStrings.h"

// The quickdata rows these lookups read, named after the Wii's templates (GetRow<HouseData>
// and so on). Only the fields read here are known.
struct HouseData {
    ELocString mName;    // 0x00
    u8 pad_0x4[0x20];    // 0x04
    u32 mLevelId;        // 0x24
    u32 mGrassShaderId;  // 0x28
};

struct PDAStrings {
    ELocString mText; // 0x00
};

struct MemCardStrings {
    ELocString mText; // 0x00
};

// Wii: GenderStrings, a row per "GS<nn>" name with two texts; GetGenderString returns the
// first when its flag is set. Which gender each is was not checked.
struct GenderStrings {
    ELocString field_0x0; // 0x00
    ELocString field_0x4; // 0x04
};

// The C library's character classes (0x509428), as its isdigit macro reads them: bit 2 is a
// digit. The game indexes with the signed character.
extern "C" const char _ctype_[];
#define CTYPE_ISDIGIT(c) ((_ctype_ + 1)[(int)(c)] & 4)

struct RelationshipTable {
    u32 mId;             // 0x00
    u8 pad_0x4[0x14];    // 0x04
};
STATIC_ASSERT(RelationshipTable, sizeof(RelationshipTable) == 0x18);

namespace Level {
struct LevelData {
    const LightingSequence *mLightingSequence; // 0x00
    u8 pad_0x4[0x1c];                          // 0x04
};
STATIC_ASSERT(LevelData, sizeof(LevelData) == 0x20);

struct WorldData {
    VECTOR<LevelData> mLevels; // 0x00  one per house, from house 1
};
}

ELocString EGlobal::HouseNameText(const char *name)
{
    if (name == 0)
        return _emptyString;
    const ERQTable *table = mGameQuickdata->GetTable("HouseData");
    const HouseData *row = (const HouseData *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0)
        return _emptyString;
    return row->mName;
}

u32 EGlobal::GetHouseLevelId(const char *name)
{
    if (name == 0)
        return 0;
    const ERQTable *table = mGameQuickdata->GetTable("HouseData");
    const HouseData *row = (const HouseData *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0)
        return 0;
    return row->mLevelId;
}

u32 EGlobal::GetHouseGrassShaderId(const char *name)
{
    if (name == 0)
        return 0;
    const ERQTable *table = mGameQuickdata->GetTable("HouseData");
    const HouseData *row = (const HouseData *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0)
        return 0;
    return row->mGrassShaderId;
}

// The table comes through GetTableOut; with a plain GetTable the game's reload of
// table->rows was 6 words off (parked rounds 4 to 6).
// BUG: house - 1 == size passes the bounds test and reads past the end.
const Level::LightingSequence *EGlobal::GetHouseLightingSequence(int house) const
{
    const ERQTable *table;
    GetTableOut(_globals.mLevelQuickdata, "WorldData", &table);
    if (table->count < 1 || ((const Level::WorldData *)table->rows)->mLevels.size() < house - 1)
        return _globals.GetDefaultLightingSequence();
    return ((const Level::WorldData *)table->rows)->mLevels[house - 1].mLightingSequence;
}

const Level::LightingSequence *EGlobal::GetDefaultLightingSequence() const
{
    const ERQTable *table = _globals.mLevelQuickdata->GetTable("LevelLightingSequence");
    if (table != 0)
        return (const Level::LightingSequence *)_globals.mLevelQuickdata->GetRow(table, "Default");
    return 0;
}

// As GetHouseLightingSequence: the table comes through GetTableOut (parked rounds 4 to 6).
const Level::LevelData *EGlobal::GetLevelData(int house) const
{
    const ERQTable *table;
    GetTableOut(_globals.mLevelQuickdata, "WorldData", &table);
    if (table->count < 1 || ((const Level::WorldData *)table->rows)->mLevels.size() < house - 1)
        return 0;
    return &((const Level::WorldData *)table->rows)->mLevels[house - 1];
}

const Level::WorldData *EGlobal::GetWorldData() const
{
    const ERQTable *table = _globals.mLevelQuickdata->GetTable("WorldData");
    if (table->count == 0)
        return 0;
    return (const Level::WorldData *)table->rows;
}

// A row of NewUIStrings, or the text given converted to 16-bit characters.
ELocString EGlobal::GetNewUIString(const char *name, const char *text)
{
    if (name == 0)
        return _emptyString;
    const ERQTable *table = mGameQuickdata->GetTable("NewUIStrings");
    const NewUIStrings *row = (const NewUIStrings *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0 && text == 0) {
        row = (const NewUIStrings *)_globals.mGameQuickdata->GetRow(table, "deprecated_string_message");
    } else if (text != 0 && strlen(text) < 0x404) {
        u16 buffer[0x404];
        const u16 *characters = buffer;
        CopyCharStrToWString(text, buffer, sizeof(buffer));
        // BUG: the string returned points into this stack frame.
        ELocString result;
        result.entry = (const ELocEntry *)&characters;
        return result;
    }
    if (row == 0)
        return _emptyString;
    return row->mText;
}

// Wii: WantCategory, a row per want category, and its WantItem list (12 bytes an item: the
// loop steps 0xC). Only the fields GetWantFearCategoryString reads are named.
struct WantItem {
    u16 mId;          // 0x00
    ELocString mText; // 0x04
    u32 field_0x8;    // 0x08
};

struct WantCategory {
    int mId;                 // 0x00
    VECTOR<WantItem> mItems; // 0x04
};

// Searches the categories for the id, then that category's items; _emptyString if either
// is missing.
ELocString EGlobal::GetWantFearCategoryString(int category, int item)
{
    const ERQTable *table;
    GetTableOut(mGameQuickdata, "WantCategory", &table);
    if (table) {
        const WantCategory *rows = (const WantCategory *)table->rows;
        for (int i = 0; i < (int)table->count; i++) {
            if (rows[i].mId == category) {
                const VECTOR<WantItem> &items = rows[i].mItems;
                for (int j = 0; j < items.size(); j++) {
                    if (items[j].mId == item)
                        return items[j].mText;
                }
                break;
            }
        }
    }
    return _emptyString;
}

// Wii: the fallback is GetNewUIString("deprecated_string_message", 0), which PS2 inlines with
// its unused 0x808-byte buffer; the Wii calls isdigit, which PS2 expands.
ELocString EGlobal::GetGenderString(const char *name, bool a)
{
    ELocString fallback = _globals.GetNewUIStringInline("deprecated_string_message", 0);
    if (name == 0 || strncmp("GS", name, 2) != 0 || strlen(name) != 4)
        return fallback;
    if (!CTYPE_ISDIGIT(name[2]) || !CTYPE_ISDIGIT(name[3]))
        return fallback;
    unsigned int number = 0;
    Sscanf(name + 2, "%d", &number);
    if (number >= 100)
        return fallback;
    const ERQTable *table = mGameQuickdata->GetTable("GenderStrings");
    const GenderStrings *row = (const GenderStrings *)_globals.mGameQuickdata->GetRow(table, name);
    if (row != 0) {
        if (a)
            return row->field_0x0;
        return row->field_0x4;
    }
    return fallback;
}

ELocString EGlobal::GetPDAString(const char *name)
{
    if (name == 0)
        return _emptyString;
    const ERQTable *table = mGameQuickdata->GetTable("PDAStrings");
    const PDAStrings *row = (const PDAStrings *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0)
        return _emptyString;
    return row->mText;
}

// The table is fetched through GetTableOut, whose out-parameter leaves the game's second
// null test; parked until round 7 for want of it.
const RelationshipTable *EGlobal::GetRelationshipTableRow(u32 id)
{
    if (id == 0)
        return 0;
    const ERQTable *table;
    GetTableOut(mGameQuickdata, "RelationshipTable", &table);
    if (table) {
        const RelationshipTable *rows = (const RelationshipTable *)table->rows;
        for (int i = 0; i < (int)table->count; i++) {
            if (rows[i].mId == id)
                return &rows[i];
        }
    }
    return 0;
}

ELocString EGlobal::GetMemCardString(const char *name)
{
    if (name == 0)
        return _emptyString;
    const ERQTable *table = mGameQuickdata->GetTable("MemCardStrings");
    const MemCardStrings *row = (const MemCardStrings *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0)
        return _emptyString;
    return row->mText;
}

// Wii: SpriteIdToResIdNode, a row of the sprite table, sorted by sprite id. 12 bytes.
struct SpriteIdToResIdNode {
    u32 mSpriteId;    // 0x00
    u32 field_0x4;    // 0x04
    u32 field_0x8;    // 0x08
};

// The sprite table's copy of FindRes (core2/ResFileData.h has the template), written as a
// specialization because only this file uses it. The Wii's recursion is a loop on PS2.
template <>
const SpriteIdToResIdNode *FindRes(const SpriteIdToResIdNode *begin, const SpriteIdToResIdNode *end, int id)
{
    // One variable holds the count and then the difference, as the game's a3 does.
    int count = end - begin;
    if (count <= 0)
        return 0;
    if (count == 1) {
        if (begin->mSpriteId == id)
            return begin;
        return 0;
    }
    const SpriteIdToResIdNode *middle = begin + count / 2;
    count = id - middle->mSpriteId;
    if (count == 0)
        return middle;
    if (count > 0)
        return FindRes(middle + 1, end, id);
    return FindRes(begin, middle, id);
}

const SpriteIdToResIdNode *EGlobal::ConvertSpriteIdToResId(u32 spriteId)
{
    const ERQTable *table = mSpriteQuickdata->GetTable("SpriteIdToResIdNode");
    const SpriteIdToResIdNode *rows = (const SpriteIdToResIdNode *)table->rows;
    return FindRes(rows, rows + table->count, spriteId);
}

int GetSimulatorFunds()
{
    if (GetSimulator() == 0)
        return 0;
    return GetSimulator()->GetFunds();
}

bool SetSimulatorFunds(int funds)
{
    if (GetSimulator() == 0)
        return false;
    GetSimulator()->SetFunds(funds);
    return true;
}

int GetSimPetPoints()
{
    return 0;
}

void LoadHousePreloadDataset(int lot, char *suffix)
{
    char name[0x40];
    Sprintf(name, "lot_%02d%s", lot, suffix);
    _datasetman.AddRefAsync(name);
    EResourceManager::CalcId(name, true);
}

// Wii: the three debug cheats author mode turns on, as bytes there.
void EGlobal::SetAuthorModeCheats()
{
    mEnableFreeItems = 1;
    mEnableClothingCatalog = 1;
    field_0x414 = 1;
}

cXPerson *EGlobal::GetSelectedPerson() const
{
    return mPlayerPerson;
}

ELocString EGlobal::GetLiveModeMenuUIString(const char *name) const
{
    return _emptyString;
}

int EGlobal::GetPlayerCheats() const
{
    return mPlayerCheats;
}

bool EGlobal::IsPlayerCheatOn(int cheat) const
{
    // The mask as its own local: written inline, GCC tests (cheats >> cheat) & 1 instead.
    int mask = 1 << cheat;
    return (mPlayerCheats & mask) != 0;
}

void EGlobal::SetStartStallTimer()
{
}

void EGlobal::TraceStallTimer(char *label)
{
}
