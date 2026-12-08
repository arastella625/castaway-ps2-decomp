#ifndef GAME_SIMULATOR_CORE2_RESFILEDATA_H
#define GAME_SIMULATOR_CORE2_RESFILEDATA_H

#include "common/types.h"
#include "common/Vector.h"
#include "common/EGlobal.h"

class SlotDescriptor;
struct PropRefTable;

// Wii: SlotDescList, one slot list in a loaded quick-data file, 8 bytes. Copied whole into
// QuickDataSlotDescList (Wii's operator=; PS2 copies the 8 bytes with ldl/sdl).
struct SlotDescList {
    VECTOR<SlotDescriptor> mSlots; // 0x00
    u16 mID;                       // 0x04  the resource ID (LoadFromIndex sets it with lhu)
    u8 pad_0x6[0x2];
};

// Wii: SndInfo, one sound entry of a loaded quick-data file, 8 bytes.
struct SndInfo {
    u32 field_0x0; // 0x00  the resource ID FindRes looks for
    u32 field_0x4; // 0x04  what QuickDataSoundInfo keeps at +0x4C
};

// Wii: CatalogData, one catalogue entry of an object's file, 16 bytes, sorted by ID.
struct CatalogData {
    int mID;                 // 0x00  what FindRes looks for
    ELocString mName;        // 0x04
    ELocString mDescription; // 0x08
    ELocString mShortName;   // 0x0c
};

// Ours: what iResFile::GetResFileData returns for a quick-data file, as far as the loads read
// it. The tables are sorted by resource ID for FindRes.
struct ResFileData {
    u8 pad_0x0[0x8];
    VECTOR<PropRefTable> mPropTables; // 0x08
    // The id of the file's EREdithTreeSet resource (ResourceBehaviorTree::GetFromDataID).
    u32 mTreeSetID;                   // 0x0c
    u8 pad_0x10[0x8];
    VECTOR<SndInfo> mSounds;          // 0x18
    VECTOR<CatalogData> mCatalog;      // 0x1c  CatalogResourceImpl::Load
    u8 pad_0x20[0x8];
    VECTOR<SlotDescList> mSlotLists;  // 0x28
};

// Wii: FindRes<const T>, a search of a sorted table by resource ID; null when it is not there.
// 0x1E5F80 for property tables, 0x1E6070 slot lists, 0x1E6208 sounds, 0x1E6278 tree-table
// entries, 0x257FA0 catalogue entries.
template <class T>
T *FindRes(T *begin, T *end, int id);

#endif
