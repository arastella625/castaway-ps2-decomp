#ifndef GAME_UI_TARGETS_S2C_R2LTARGET_H
#define GAME_UI_TARGETS_S2C_R2LTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialog.h"
#include "game/ui/core/HelpDialogCallback.h"

// Wii: R2LRecord, one entry of R2LTarget's list, 0x28 bytes. The destructor frees the array
// with delete[] and the strings at +0x10 and +0xC of each entry, last first. Only those two
// members and the neighbour are known.
class R2LRecord {
public:
    u32 pad_0x0;
    class Neighbor *mNeighbor; // 0x04  name ours
    u32 pad_0x8;
    BString2 field_0xc;  // 0x0c
    BString2 field_0x10; // 0x10
    u8 pad_0x14[0x14];
};

// Wii: R2LTarget, a UI target (its strings say "R2L"). PS2 vtable 0x4CE0F0: the destructor
// (0x2B6A40) stores it at +0x84, Draw is UIObjectBase's. A HelpDialogCallback is its second
// base, whose vptr the destructor stores at 0x88 (0x4CE0D8, R2L's own: Wii's slot is
// R2LTarget::onHelpDialogSelection). The fields are Wii's less 0x1C up to the UIDialog, from
// the Wii destructor; PS2 has no WiiMoteToGridInteractor. Names ours.
class R2LTarget : public UIObjectBase, public HelpDialogCallback {
public:
    u32 mFilter;           // 0x8c  Wii 0xA8, the button filter the destructor pops
    R2LRecord *mRecords;   // 0x90  Wii 0xAC, from new[]
    int mTotalInventory;   // 0x94  Wii 0xB0, what Flash reads as "R2L_TotInv"
    u8 pad_0x98[0x54];
    BString2 field_0xec;   // 0xec  Wii 0x108
    u8 pad_0xf0[0xc];
    UIDialog mDialog;      // 0xfc  Wii 0x118
    HelpDialog mHelpDialog; // 0x190 Wii 0x1B8

    virtual ~R2LTarget();                                          // 0x2B6A40
    virtual void SetVariable(const char *name, const char *value); // 0x2B6C70
    virtual int GetVariable(const char *name);                     // 0x2C0AF0, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2B6F40
    virtual void Update();                                         // 0x2C0B98, empty

    virtual void onHelpDialogSelection(int selection); // 0x2C0BA8, empty (Wii's too)
};

// For qsort over the records: people here first, then the family by ID, then by name.
int sort_records_by_name(const void *a, const void *b); // 0x2B72E8

#endif
