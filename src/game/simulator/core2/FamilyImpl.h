#ifndef GAME_SIMULATOR_CORE2_FAMILYIMPL_H
#define GAME_SIMULATOR_CORE2_FAMILYIMPL_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Family.h"

class ReconBuffer;

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
// Its vptr is Family's, at 0; the destructor (0x249260) is declared after Family's slots,
// which is not yet its Wii slot.
class FamilyImpl : public Family {
public:
    u8 pad_0x4[0x4];
    s32 field_0x8; // 0x08
    s32 field_0xc; // 0x0c
    s32 field_0x10; // 0x10
    u32 field_0x14; // 0x14
    u32 field_0x18; // 0x18
    s32 field_0x1c; // 0x1c
    s32 mFriendCount; // 0x20
    s32 mFriendCountDirty; // 0x24  SetFriendCount clears it
    u8 pad_0x28[0x10];
    s32 mFlags; // 0x38  1 phone, 2 baby, 4 just moved in, 8 freeplay, 0x10 finished CAS
    u8 mInventory[4]; // 0x3c  only its address is known: GetInventory returns it

    virtual ~FamilyImpl(); // 0x249260
    s32 GetNumber();
    void SetNumber(int value);
    s32 GetHouseNumber();
    void SetHouseNumber(int value);
    s32 GetCreationOrder();
    void SetCreationOrder(int value);
    int GetFunds();
    u32 GetPetPoints();
    s32 GetHouseValue();
    void SetHouseValue(int value);
    int GetStatValue(int a) const;
    int GetStatRef(int a, const s16 * *b);
    bool ShouldSerializeMotives();
    int MyDoCommand(s16 a, int b);
    void SetFriendCount(int count);
    void SetFriendCountDirty(bool dirty);
    int GetHasPhone();
    void SetHasPhone(bool a);
    int GetHasBaby();
    void SetHasBaby(bool a);
    int GetJustMovedIn();
    void SetJustMovedIn(bool a);
    int GetIsFreeplay();
    void SetIsFreeplay(bool a);
    int GetHasFinishedCaf();
    void SetHasFinishedCaf(bool a);
    InventoryItems *GetInventory();
    void ClearFamily();                      // 0x249718
    void DoStream(ReconBuffer *buffer, int a); // 0x1EEBB0
};

#endif
