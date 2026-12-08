#ifndef GAME_SIMULATOR_OBJECTDATA_TREETABLEQUICKDATA_H
#define GAME_SIMULATOR_OBJECTDATA_TREETABLEQUICKDATA_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/objectdata/TreeTableEntryQuickData.h"

class ITreeTableEntry;
class StringBuffer;

// Wii: TreeTable, the loaded table a TreeTableQuickData wraps. Its methods are inlined here.
struct TreeTable {
    TreeTableEntry *mEntries; // 0x00  from new[]: the count is the word before it
    s16 mNumMotiveAds;        // 0x04  Wii: CountMotiveAds
    s16 mID;                  // 0x06  Wii: GetID
    s16 mPrefixCheckTreeID;   // 0x08  Wii: GetPrefixCheckTreeID

    int CountEntries() const
    {
        if (mEntries)
            return ((const int *)mEntries)[-1];
        return 0;
    }
    // Wii: VECTOR<TreeTableEntry>'s begin, end and operator[].
    const TreeTableEntry *begin() const { return mEntries; }
    const TreeTableEntry *end() const { return mEntries + CountEntries(); }
    const TreeTableEntry &operator[](int i) const { return mEntries[i]; }

    // Wii: the entry index for a resource ID, a tree and index pair, or an order position;
    // -1 when there is none. Out of line in core2's unit.
    int GetIndexOfResource(s16 id) const;           // 0x1E4028
    int GetIndexByTreeID(s16 tree, s16 index) const; // 0x1E40A0
    int GetIndexOfNthOrderedEntry(int n) const;      // 0x1E4118
    const TreeTableEntry *GetNthEntry(int n) const;  // 0x1E3C08
};

// Wii: TreeTableQuickData, a tree table read from quick data. The virtual functions are in the
// Wii vtable's order (PS2's vtable is 0x4BD0D8, which the constructor stores): Release deletes
// through slot 32 and the entry lookups call slot 14, GetNthEntry const, as on Wii. The
// non-const lookups and the editing functions are empty, since quick data is read-only. Its
// interface ID is 0x6BF32230.
class TreeTableQuickData : public IConsoleUnknown {
public:
    TreeTableQuickData();
    virtual int QueryInterface(u32 id, void **out);
    virtual int AddRef();
    virtual int Release();
    virtual ObjectDataID GetDataID() const;
    virtual int LoadFromDataID(const ObjectDataID &id);
    virtual int LoadFromIndex(u32 a, int b);
    virtual int SaveDataByID(const ObjectDataID &a);
    virtual int GetResourceName(StringBuffer &a) const;
    virtual int SetResourceName(const StringBuffer &a);
    virtual int GetDataSourceType() const;
    virtual int LoadOnlyNameAndIDFromIndex(u32 a, int b);
    virtual s16 GetID() const;
    virtual int CountMotiveAds() const;
    virtual int CountEntries() const;
    virtual ITreeTableEntry *GetNthEntry(int n) const;
    virtual int GetNthEntry(int a);
    virtual ITreeTableEntry *GetEntryByIndex(int index) const;
    virtual int GetEntryByIndex(int a);
    virtual ITreeTableEntry *GetEntryByTreeID(s16 tree, s16 index) const;
    virtual ITreeTableEntry *GetNthOrderedEntry(int n) const;
    virtual int GetNthOrderedEntry(int a);
    virtual int AddEntry(s16 a, s16 b);
    virtual int RemoveEntry(const ITreeTableEntry *a);
    virtual s16 GetPrefixCheckTreeID() const;
    virtual void SetPrefixCheckTreeID(s16 a);
    virtual void SwapEntries(int a, int b);
    virtual bool AreOrderIndicesValid() const;
    virtual void SetName(const StringBuffer &a);
    // Both return -45: a quick-data table cannot be saved.
    virtual int Save(u32 file, s16 id);
    virtual int Save();
    virtual int GetIsTuned() const;
    virtual void SetIsTuned(bool a);
    virtual ~TreeTableQuickData();
    // 0 when the table loaded, else -50.
    virtual int Load(u32 file, s16 id);

    TreeTable *field_0x4; // 0x04  null until loaded; Wii: GetImplementation
    // The entry objects handed out so far, one per table entry, made on first use.
    eastl::vector<ConsoleAutoRefCount<TreeTableEntryQuickData>, eastl::allocator> mEntryCache; // 0x08
    ObjectDataID mID;     // 0x18  Wii: GetDataID copies it out
    s32 field_0x20;       // 0x20  the reference count

    const TreeTable *GetImplementation() const { return field_0x4; }
};

#endif
