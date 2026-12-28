#ifndef GAME_SIMULATOR_CORE_LOTHELPER_H
#define GAME_SIMULATOR_CORE_LOTHELPER_H

#include "common/types.h"

// Wii: LotHelper, which lots use which data set. One of them is part of Neighborhood (Wii 0x188).
// The entries up to mCount are sorted by GUID; new ones wait after them until
// FinalizeQueuedResFileAdds sorts them in. Field names ours.
class LotHelper {
public:
    s16 mCount;       // 0x0000
    u32 mGuids[1024]; // 0x0004
    u32 mLots[1024];  // 0x1004  bit n - 1 for lot n
    s16 mQueuedCount; // 0x2004
    // 0x2008 bytes in all.

    // Wii's names; Neighborhood::DoStream inlines both.
    inline void ResetResFiles();
    inline void DoStream(class ReconBuffer *buffer, int version);
    // The data set's index. One that isn't there is queued, with no lots.
    int findResFileObjectIndex(u32 guid);                // 0x1FC728
    void FinalizeQueuedResFileAdds();                    // 0x1FC618
    void FlagDatasetForLot(u32 guid, int lot, bool used); // 0x24FA20
    // Wii's names: load, or let go of, every data set flagged for the lot.
    void AddRefObjectsInLot(int lot); // 0x24FAD8
    void DelRefObjectsInLot(int lot); // 0x24FB48
    void ResetFlagsForLot(int lot);                      // 0x24F9D8  Wii's name
};

#endif
