#ifndef GAME_SIMULATOR_CORE2_SOUNDINFO_H
#define GAME_SIMULATOR_CORE2_SOUNDINFO_H

#include "common/types.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/utility/StringBuffer.h"

// Wii: SoundInfo, the abstract base of QuickDataSoundInfo. Its Wii vtable has bodies only for
// GetDataID, GetResourceName and SetResourceName (slots 3, 7 and 8); the rest are pure. Written
// here as plain members until QuickDataSoundInfo is moved onto it: the vptr is the pad at 0.
class SoundInfo {
public:
    u8 pad_0x0[0x4];
    u8 mResourceName[0x48]; // 0x04  a StringBuffer
    u8 pad_0x4c[0x4];
    ObjectDataID mDataID;   // 0x50

    ObjectDataID GetDataID() const;
    int GetResourceName(StringBuffer &name) const;
    int SetResourceName(const StringBuffer &name);
};

#endif
