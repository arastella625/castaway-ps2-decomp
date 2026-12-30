#ifndef GAME_SIMULATOR_CORE2_RESFILEDATA_H
#define GAME_SIMULATOR_CORE2_RESFILEDATA_H

#include "common/types.h"
#include "common/Vector.h"
#include "common/EGlobal.h"

class SlotDescriptor;
class ObjDefinition;
struct PropRefTable;

// Wii: SlotDescList, one slot list in a loaded quick-data file, 8 bytes. Copied whole into
// QuickDataSlotDescList (Wii's operator=; PS2 copies the 8 bytes with ldl/sdl).
struct SlotDescList {
    VECTOR<SlotDescriptor> mSlots; // 0x00
    // The resource ID, a word: FindRes compares it with lw; LoadFromIndex's lhu is GCC
    // narrowing it for SetResourceID.
    int mID;                       // 0x04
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

// Wii: AStringSet, one string set of a loaded quick-data file, 12 bytes.
struct AStringSet {
    VECTOR<const char *> mStrings; // 0x00  QuickResFile::GetString, 1-based
    u8 pad_0x4[0x4];
    s16 mID;        // 0x08  what FindRes looks for
    u8 pad_0xa[0x2];
};

// Wii: ObjFnData, one object-function table of a loaded quick-data file, 0x90 bytes: the tree
// behind each of the 35 entry points, then each one's check tree (ObjFnTableQuickData's
// GetTreeID and GetCheckTreeID).
struct ObjFnData {
    int mID;              // 0x00  what FindRes looks for
    s16 mTrees[35];       // 0x04
    s16 mCheckTrees[35];  // 0x4a
};

// Wii: WStringSet, one set of localised strings, 12 bytes.
struct WStringSet {
    VECTOR<ELocString> mStrings; // 0x00  QuickStringSet::GetLocString, 1-based
    u8 pad_0x4[0x4];
    s16 mID;        // 0x08  what FindRes looks for
    u8 pad_0xa[0x2];
};

// Wii: BehaviorConstants, one constants table of a loaded quick-data file, 16 bytes. Only its
// ID is known.
struct BehaviorConstants {
    int mID;        // 0x00  what FindRes looks for
    u8 pad_0x4[0xc];
};

// Wii: AnimRefTable, 8 bytes. Only its ID is known.
struct AnimRefTable {
    u8 pad_0x0[0x4];
    s16 mID;        // 0x04  what FindRes looks for
    u8 pad_0x6[0x2];
};

// Wii: FloatConstantsData, 8 bytes. Only its ID is known.
struct FloatConstantsData {
    VECTOR<struct FloatConstantItem> mItems; // 0x00  sorted by name (FloatConstantsQuickData)
    int mID;        // 0x04  what FindRes looks for
};

// Ours: what iResFile::GetResFileData returns for a quick-data file, as far as the loads read
// it. The tables are sorted by resource ID for FindRes.
struct ResFileData {
    // The file's object definitions, sorted by resource ID (ObjectDataObjDefinition's
    // LoadFromQDataByID searches them with FindResIndirect).
    VECTOR<ObjDefinition *> mObjDefinitions; // 0x00
    u8 pad_0x4[0x4];
    VECTOR<PropRefTable> mPropTables; // 0x08
    // The id of the file's EREdithTreeSet resource (ResourceBehaviorTree::GetFromDataID).
    u32 mTreeSetID;                   // 0x0c
    VECTOR<AStringSet> mStringSets;   // 0x10  QuickResFile::GetString
    VECTOR<WStringSet> mLocStringSets; // 0x14  QuickStringSet::SetLocInfo
    VECTOR<SndInfo> mSounds;          // 0x18
    VECTOR<CatalogData> mCatalog;      // 0x1c  CatalogResourceImpl::Load
    u8 pad_0x20[0x4];
    VECTOR<struct TreeTable> mTreeTables; // 0x24  TreeTableQuickData::LoadFromDataID
    VECTOR<SlotDescList> mSlotLists;  // 0x28
    VECTOR<ObjFnData> mObjFnTables;   // 0x2c  ObjFnTableQuickData::Load
    VECTOR<FloatConstantsData> mFloatConstants; // 0x30  FloatConstantsQuickData::Load
    // The semi-global file's data, or 0 (ResourceBehavior::Init). Name ours.
    ResFileData *mSemiGlobal;         // 0x34
};

// Wii: FindRes<const T>, a search of a sorted table by resource ID; null when it is not there.
// Twelve copies, by element size and key matched to the Wii's twelve (core2/FindRes.cpp has
// them, with their addresses).
template <class T>
T *FindRes(T *begin, T *end, int id);

// Wii: FindResIndirect<T>, the same over a table of pointers, by the ID each one points at.
// 0x25DC20 for object definitions.
template <class T>
const T *FindResIndirect(const T *begin, const T *end, int id);

#endif
