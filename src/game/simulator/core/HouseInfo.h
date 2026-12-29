#ifndef GAME_SIMULATOR_CORE_HOUSEINFO_H
#define GAME_SIMULATOR_CORE_HOUSEINFO_H

#include "common/types.h"
#include "game/simulator/utility/StringBuffer2.h"

// Wii: FamilyInfo and HouseInfo, what Neighborhood::GetHouseInfo fills in for a house. Field
// names ours.
struct FamilyInfo {
    int mNumber;         // 0x00  the family's, -1 for none
    StringBuffer2 mName; // 0x04
    u16 mBuffer[0x80];   // 0x0c

    FamilyInfo() : mNumber(-1), mName(mBuffer, 0x80) {}
};

struct HouseInfo {
    int field_0x0;      // 0x00  three flags from the simulator's saved words
    int field_0x4;      // 0x04
    int field_0x8;      // 0x08
    int mValue;         // 0x0c  what a family leaving the house gets
    FamilyInfo mFamily; // 0x10
    u8 pad_0x11c[0xc];  // 0x11c
    int mHouse;         // 0x128

    HouseInfo() : field_0x0(0), field_0x4(0), field_0x8(0), mValue(0) {}
};

#endif
