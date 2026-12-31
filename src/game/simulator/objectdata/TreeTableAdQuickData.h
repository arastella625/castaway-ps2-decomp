#ifndef GAME_SIMULATOR_OBJECTDATA_TREETABLEADQUICKDATA_H
#define GAME_SIMULATOR_OBJECTDATA_TREETABLEADQUICKDATA_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core2/TreeTableAdScratch.h"

// Wii: TreeTableAd, one advertisement of a tree-table entry, 8 bytes (GetRangeRef steps by 8).
struct TreeTableAd {
    s16 field_0x0; // 0x00  Wii: GetPersonalityVarRef
    s16 field_0x2; // 0x02  Wii: GetMin, GetMinRef
    s16 field_0x4; // 0x04  Wii: GetRange, GetRangeRef
    s16 mAdID;     // 0x06  Wii: GetAdID

    // Wii: a function, inlined on PS2 (GetAdByID's empty one).
    TreeTableAd() : field_0x0(0), field_0x2(0), field_0x4(0), mAdID(0) {}
    int GetAdID() const { return mAdID; } // Wii

    // Wii: TreeTableAd::GetMax, min plus range. An int: the sum is not narrowed.
    int GetMax() const { return field_0x2 + field_0x4; }
};

// Wii: TreeTableAdQuickData, an ad read from quick data: a pointer into the loaded table and a
// reference count. The setters and operator= are empty, since quick data is read-only. Its
// vtable is 0x4BD460 (the destructor stores it); its interface ID is ITreeTableAd's, 0x6BF32227.
class TreeTableAdQuickData : public ITreeTableAd {
public:
    const TreeTableAd *field_0x4; // 0x04  cleared by the destructor
    s32 field_0x8;                // 0x08  the reference count

    // Wii: a function; PS2 inlines it (TreeTableEntryQuickData::GetAd).
    TreeTableAdQuickData(const TreeTableAd *ad) : field_0x4(ad), field_0x8(0) {}

    int QueryInterface(u32 id, void **out);
    int AddRef();
    int Release();
    ITreeTableAd &operator=(const ITreeTableAd &other);
    s16 GetPersonalityAd() const;
    void SetPersonalityAd(int a);
    s16 GetMin() const;
    void SetMin(int a);
    int GetMax() const;
    void SetMax(int a);
    s16 GetRange() const;
    void SetRange(int a);
    virtual ~TreeTableAdQuickData();
};

#endif
