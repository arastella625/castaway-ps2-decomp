#ifndef GAME_LEVEL_EORDERTABLEDATA_H
#define GAME_LEVEL_EORDERTABLEDATA_H

#include "common/types.h"
#include "common/EVec3.h"

// Wii: EOrderTableData, one entry of the house's draw order table. 0x3C bytes: the resource
// set's vector of them is indexed with a divide by 60 (ObjectManipulator::PreDraw).
struct EOrderTableData {
    typedef void (*Callback)(class ELevelDrawData &data, EOrderTableData *entry);

    EOrderTableData *mNext; // 0x00  the next of its list
    int field_0x4;       // 0x04  0x2000 at the start
    int field_0x8[3];    // 0x08
    const EVec3 *mPos;   // 0x14
    int field_0x18;      // 0x18
    int field_0x1c;      // 0x1c
    void *mOwner;        // 0x20  EHouse::InsertHouseObject points it into the house. Name ours
    f32 field_0x24;      // 0x24
    Callback mCallback;  // 0x28
    int mPlayer;         // 0x2c
    int field_0x30[3];   // 0x30

    EOrderTableData()
    {
        mNext = 0;
        field_0x4 = 0x2000;
        field_0x8[0] = 0;
        field_0x8[1] = 0;
        field_0x8[2] = 0;
        mPos = 0;
        field_0x18 = 0;
        field_0x1c = 0;
        mOwner = 0;
        field_0x24 = 1.0f;
        mCallback = 0;
        mPlayer = 0;
        field_0x30[0] = 0;
        field_0x30[1] = 0;
        field_0x30[2] = 0;
    }
    // Wii: SetDefaults__15EOrderTableDataFv, a function of its own in game/interactor; inlined
    // on PS2 (the constructors of PlumbBob and EHouse). The order of the stores is the Wii's.
    void SetDefaults()
    {
        field_0x8[0] = 0;
        field_0x4 = 0x2000;
        mPos = 0;
        field_0x18 = 0;
        field_0x1c = 0;
        mOwner = 0;
        field_0x24 = 1.0f;
        mCallback = 0;
        mPlayer = 0;
        field_0x30[0] = 0;
        field_0x30[1] = 0;
        field_0x30[2] = 0;
    }
};

#endif
