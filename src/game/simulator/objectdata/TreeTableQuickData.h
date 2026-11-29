#ifndef GAME_SIMULATOR_OBJECTDATA_TREETABLEQUICKDATA_H
#define GAME_SIMULATOR_OBJECTDATA_TREETABLEQUICKDATA_H

#include "common/types.h"
#include "game/simulator/core/Behavior.h"

class ITreeTableEntry;
class StringBuffer;
struct TreeTableEntry;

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
};

// Generated from the Wii symbol names and the PS2 code of each function. Only the functions
// decompiled so far are declared, as plain member functions: the base class, the vtable order
// and the full layout are not known yet. Return types are guesses, and the fields are only
// the ones these functions touch. The names come from pkg/castaway_ps2_names.csv, mostly its
// vtable pairing tiers; a one-instruction body cannot confirm that a name is right.
class TreeTableQuickData {
public:
    u8 pad_0x0[0x4];
    TreeTable *field_0x4; // 0x04  null until loaded
    u8 pad_0x8[0x10];
    ObjectDataID mID; // 0x18  Wii: GetDataID copies it out
    s32 field_0x20; // 0x20

    s16 GetID() const;
    int CountMotiveAds() const;
    int CountEntries() const;
    s16 GetPrefixCheckTreeID() const;
    int LoadFromIndex(u32 a, int b);
    int GetResourceName(StringBuffer &a) const;
    int SetResourceName(const StringBuffer &a);
    int LoadOnlyNameAndIDFromIndex(u32 a, int b);
    void SwapEntries(int a, int b);
    int GetNthEntry(int a);
    int GetEntryByIndex(int a);
    int GetNthOrderedEntry(int a);
    void SetName(const StringBuffer &a);
    bool AreOrderIndicesValid() const;
    int GetIsTuned() const;
    void SetIsTuned(bool a);
    int AddEntry(s16 a, s16 b);
    int RemoveEntry(const ITreeTableEntry *a);
    void SetPrefixCheckTreeID(s16 a);
    int SaveDataByID(const ObjectDataID &a);
    int GetDataSourceType() const;
    ObjectDataID GetDataID() const;
    // Both return -45: a quick-data table cannot be saved.
    int Save();
    int Save(u32 file, s16 id);
    void AddRef();
};

#endif
