#ifndef GAME_EHOUSE_H
#define GAME_EHOUSE_H

#include "common/types.h"

class EOrderTableData;

// Wii: EHouse, the lot's drawable house; _globals.mHouse is the current one.
class EHouse {
public:
    u32 pad_0x0;
    class EIObjectMan *mObjectMan; // 0x04
    u32 pad_0x8[0xd];
    int mLot; // 0x3c  Wii GetLotNum

    // Wii: a function; PS2 inlines it as a word load (MUStatesLoadHouse::Update).
    int GetLotNum() const { return mLot; }
    const char *GetHouseName(); // 0x347680, Wii's name
    void ReCalcHouse(); // 0x317F78, Wii's name
    void InsertHouseObject(EOrderTableData *data); // 0x347AB0
};

#endif
