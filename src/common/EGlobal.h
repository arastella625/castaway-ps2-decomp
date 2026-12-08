#ifndef COMMON_EGLOBAL_H
#define COMMON_EGLOBAL_H

#include "common/types.h"
#include "base/core/ewcs.h"

class ERQuickdata;
class FTilePt;
struct RelationshipTable;
namespace Level {
struct LevelData;
struct LightingSequence;
struct WorldData;
}

// Wii: ELocString, a localised string, with __opPCUs__10ELocStringCFv to read it. On PS2
// it is one pointer, returned in a register, and reading it checks that pointer for null.
// The entry it points at starts with the characters; the entry's name is ours.
struct ELocEntry {
    const u16 *characters; // 0x00
};

class ELocString {
public:
    const ELocEntry *entry; // 0x00

    operator const u16 *() const { return entry != 0 ? entry->characters : 0; }
};

// Wii: EGlobal and its instance _globals. Only what the decompiled code uses is declared.
class EGlobal {
public:
    u8 field_0x0[0x154];       // 0x000
    int mPlayerCheats;         // 0x154  Wii ClearPlayerCheats
    u8 field_0x158[0x14];      // 0x158
    class AptViewer *mAptViewer; // 0x16c  the Flash player; UIObjectBase's filter helpers use it
    u8 field_0x170[0x4];       // 0x170
    class cXPerson *mPlayerPerson; // 0x174  Wii: the Sim InventoryItems::GetTribeInventory asks
    class EHouse *mHouse;      // 0x178
    u8 field_0x17c[0x1c];      // 0x17c
    // The game's string and house tables (HouseData, NewUIStrings, PDAStrings,
    // RelationshipTable, MemCardStrings); the name is ours.
    ERQuickdata *mGameQuickdata; // 0x198
    // The sprite tables (SpriteIdToResIdNode); the name is ours.
    ERQuickdata *mSpriteQuickdata; // 0x19c
    u8 field_0x1a0[0x8];       // 0x1a0
    ERQuickdata *casQuickdata; // 0x1a8  the Create-a-Sim quickdata once it is loaded
    // The world's tables (WorldData, LevelLightingSequence); the name is ours.
    ERQuickdata *mLevelQuickdata; // 0x1ac
    u8 field_0x1b0[0x20];      // 0x1b0
    class CameraDirector *mCameraDirector; // 0x1d0  GenericSimCall 0x2A
    u8 field_0x1d4[0xc];       // 0x1d4
    class UIRouter *mRouter;   // 0x1e0  KPKTarget sends it "next" and "prev"
    u8 field_0x1e4[0xc];       // 0x1e4
    class UIScreenManager *mScreenManager; // 0x1f0  INGTarget::Update
    u8 field_0x1f4[0x4];       // 0x1f4
    class OptionsRecon *mOptionsRecon; // 0x1f8  GenericSimCall 0x32
    u8 field_0x1fc[4];         // 0x1fc
    int mTransitionType;       // 0x200
    int mPreviousLot;          // 0x204
    u8 field_0x208[0x20c];     // 0x208
    int field_0x414;           // 0x414  when set, UserCanDelete allows anything
    u8 field_0x418[0x30];      // 0x418
    int useGameStateTextures;  // 0x448  when set, texture ids are rehashed with "_GAME"
    u8 field_0x44c[0x30];      // 0x44c
    // Set by cXObject::TransitionToNewHouse for the transition type given: Wii keeps them
    // as bytes at 0x3cc to 0x3d8, PS2 as words.
    int field_0x47c;           // 0x47c  type 3, and type 5
    int field_0x480;           // 0x480  type 2, with the HUD's GotoMainMenu
    int field_0x484;           // 0x484  other types
    int field_0x488;           // 0x488
    int field_0x48c;           // 0x48c  every type but 2 and 3
    int mTransitionLot;        // 0x490  the lot for type 5, 1 otherwise
    u8 field_0x494[0x30];      // 0x494
    int field_0x4c4;           // 0x4c4  GenericSimCall 0x25 sets it to t0 != 0
    s16 mTransitioningNeighbor; // 0x4c8

    int GetTransitioningNeighborID() const { return mTransitioningNeighbor; }
    // Wii: ClearPlayerCheats, SetUIUpdateEnable and SetUIDrawEnable, inlined on PS2. The two
    // flags are globals, words on PS2 (bytes on Wii).
    void ClearPlayerCheats() { mPlayerCheats = 0; }
    void SetUIUpdateEnable(int enable) const;
    void SetUIDrawEnable(int enable) const;
    void SetSelectedPerson(class cXPerson *person);
    ELocString GetNewUIString(const char *name, const char *a);
    // GetNewUIString's body, defined inline in game/NewUIStrings.h for the callers that inline it.
    ELocString GetNewUIStringInline(const char *name, const char *a);
    // Wii's name: the text of a "GS<nn>" gender string, the first or second column by the flag;
    // the deprecated-string message when the name is not one.
    ELocString GetGenderString(const char *name, bool a); // 0x32A890
    // The quickdata lookups, in the Wii's order, which PS2 keeps. A string lookup gives
    // _emptyString for a null name or a missing row.
    ELocString HouseNameText(const char *name); // 0x34A4B8, Wii's name
    u32 GetHouseLevelId(const char *name);       // 0x34A520
    u32 GetHouseGrassShaderId(const char *name); // 0x34A580
    const Level::LightingSequence *GetHouseLightingSequence(int house) const; // 0x34A5E0
    const Level::LightingSequence *GetDefaultLightingSequence() const;        // 0x34A678
    const Level::LevelData *GetLevelData(int house) const;                    // 0x34A6D0
    const Level::WorldData *GetWorldData() const;                             // 0x34A7D0
    ELocString GetPDAString(const char *name);  // 0x34A8F8, Wii's name
    const RelationshipTable *GetRelationshipTableRow(u32 id); // 0x34A958
    ELocString GetMemCardString(const char *name);           // 0x34A9E8
    class cXPerson *GetSelectedPerson() const; // 0x34ABB0, returns mPlayerPerson
    void AdvanceSelectedPerson();              // 0x34ABC8  Wii's name, by ObjectModule's wrapper
    // Wii: GetCursorPosAsFtile, the player's cursor as a tile position.
    void GetCursorPosAsFtile(FTilePt &tile); // 0x32B438
    // Wii: ConvertSpriteIdToResId, the sprite table's row for a sprite id, or null.
    const struct SpriteIdToResIdNode *ConvertSpriteIdToResId(u32 spriteId); // 0x34AE88
    // Wii: AllocSpriteRenderer, called for each sprite slot an object gets.
    void AllocSpriteRenderer(class cXObject *object); // 0x34AD90
    // Wii: CheckForZeroExtentOverride, whether something on the tile stops the object.
    int CheckForZeroExtentOverride(const class CTilePt &tile, const class cXObject *object) const; // 0x34B188
    // Wii: TraceStallTimer, empty on both (a profiling marker with a label).
    void TraceStallTimer(char *label); // 0x34B3F0
};
extern EGlobal _globals;
// Wii: _emptyString, what the string lookups return when there is no row.
extern ELocString _emptyString; // 0x5294A8
// Wii: _dt, the length of the last frame in seconds; timers count down by it.
extern float _dt;      // 0x49FDC4
extern int gbUpdateUI; // 0x492128
extern int gbDrawUI;   // 0x492124
inline void EGlobal::SetUIUpdateEnable(int enable) const { gbUpdateUI = enable; }
inline void EGlobal::SetUIDrawEnable(int enable) const { gbDrawUI = enable; }

// Wii: ewcsncpy__FPUsPCUsUl, strncpy for 16-bit characters.
u16 *ewcsncpy(u16 *to, const u16 *from, unsigned long count);
// Wii: GetHouseNameText, the string name of house number index (1-based, clamped).
const char *GetHouseNameText(int index); // 0x347640

// ewcscpy, ewcslen and ewcscat are in base/core/ewcs.h.

// Wii: game/unity's helpers the UI targets call for the simulator's numbers. With no
// simulator, the getter gives 0 and the setter does nothing and returns false.
int GetSimulatorFunds();           // 0x34B3F8
bool SetSimulatorFunds(int funds); // 0x34B430, bool is a guess (1 or 0)
int GetSimPetPoints();             // 0x34B468, always 0 on PS2
// Wii: LoadHousePreloadDataset__FiPc. Starts loading the dataset "lot_<lot><suffix>".
void LoadHousePreloadDataset(int lot, char *suffix); // 0x34B488

#endif
