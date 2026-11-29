#ifndef GAME_SIMULATOR_CORE2_RESFILEDATA_H
#define GAME_SIMULATOR_CORE2_RESFILEDATA_H

#include "common/types.h"
#include "common/Vector.h"

class SlotDescriptor;

// Wii: SlotDescList, one slot list in a loaded quick-data file, 8 bytes. Copied whole into
// QuickDataSlotDescList (Wii's operator=; PS2 copies the 8 bytes with ldl/sdl).
struct SlotDescList {
    VECTOR<SlotDescriptor> mSlots; // 0x00
    u32 field_0x4;                 // 0x04
};

// Wii: SndInfo, one sound entry of a loaded quick-data file, 8 bytes.
struct SndInfo {
    u32 field_0x0; // 0x00  the resource ID FindRes looks for
    u32 field_0x4; // 0x04  what QuickDataSoundInfo keeps at +0x4C
};

// Ours: what iResFile::GetResFileData returns for a quick-data file, as far as the loads read
// it. The tables are sorted by resource ID for FindRes.
struct ResFileData {
    u8 pad_0x0[0x18];
    VECTOR<SndInfo> mSounds;          // 0x18
    u8 pad_0x1c[0xc];
    VECTOR<SlotDescList> mSlotLists;  // 0x28
};

// Wii: FindRes<const T>, a search of a sorted table by resource ID; null when it is not there.
// 0x1E6070 for slot lists, 0x1E6208 for sounds, 0x1E6278 for tree-table entries.
template <class T>
T *FindRes(T *begin, T *end, int id);

#endif
