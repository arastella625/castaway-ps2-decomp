#ifndef COMMON_EGLOBAL_H
#define COMMON_EGLOBAL_H

#include "common/types.h"

class ERQuickdata;
class FTilePt;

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
    u8 field_0x17c[0x2c];      // 0x17c
    ERQuickdata *casQuickdata; // 0x1a8  the Create-a-Sim quickdata once it is loaded
    u8 field_0x1ac[0x24];      // 0x1ac
    class CameraDirector *mCameraDirector; // 0x1d0  GenericSimCall 0x2A
    u8 field_0x1d4[0x24];      // 0x1d4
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
    ELocString HouseNameText(const char *name); // 0x34A4B8, Wii's name
    ELocString GetPDAString(const char *name);  // 0x34A8F8, Wii's name
    class cXPerson *GetSelectedPerson() const; // 0x34ABB0, returns mPlayerPerson
    void AdvanceSelectedPerson();              // 0x34ABC8  Wii's name, by ObjectModule's wrapper
    // Wii: GetCursorPosAsFtile, the player's cursor as a tile position.
    void GetCursorPosAsFtile(FTilePt &tile); // 0x32B438
    // Wii: AllocSpriteRenderer, called for each sprite slot an object gets.
    void AllocSpriteRenderer(class cXObject *object); // 0x34AD90
    // Wii: CheckForZeroExtentOverride, whether something on the tile stops the object.
    int CheckForZeroExtentOverride(const class CTilePt &tile, const class cXObject *object) const; // 0x34B188
};
extern EGlobal _globals;
extern int gbUpdateUI; // 0x492128
extern int gbDrawUI;   // 0x492124
inline void EGlobal::SetUIUpdateEnable(int enable) const { gbUpdateUI = enable; }
inline void EGlobal::SetUIDrawEnable(int enable) const { gbDrawUI = enable; }

// Wii: ewcsncpy__FPUsPCUsUl, strncpy for 16-bit characters.
u16 *ewcsncpy(u16 *to, const u16 *from, unsigned long count);
// Wii: GetHouseNameText, the string name of house number index (1-based, clamped).
const char *GetHouseNameText(int index); // 0x347640

// Wii: ewcscpy__FPUsPCUs and ewcslen__FPCUs, strcpy and strlen for 16-bit characters.
u16 *ewcscpy(u16 *to, const u16 *from); // 0x3DFCA0
unsigned int ewcslen(const u16 *s);     // 0x3DFC40
u16 *ewcscat(u16 *to, const u16 *from); // 0x3DFE60

#endif
