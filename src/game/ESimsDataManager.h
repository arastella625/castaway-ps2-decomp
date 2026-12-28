#ifndef GAME_ESIMSDATAMANAGER_H
#define GAME_ESIMSDATAMANAGER_H

#pragma interface

#include "game/level/EResourceManager.h"

// Wii: ESimsDataManager, which runs work on the data thread. Only the load's progress is
// declared: its fields start where EResourceManager's end, on both builds.
class ESimsDataManager : public EResourceManager {
public:
    int mLoading;   // 0xd38  Wii +0xD44; GetLoadProgress is -1 unless it is 1. Name ours.
    int mLoadCount; // 0xd3c  Wii +0xD48  done so far. Name ours.
    int mLoadTotal; // 0xd40  Wii +0xD4C  name ours

    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
    // How much of the load is done, 0 to 1, or -1 when there is none.
    f32 GetLoadProgress(); // 0x3473C0
    void FlushCommands();  // 0x347498
    void QueueCASCommand(class CasSimRenderer *renderer, u32 command); // 0x317120
};

extern ESimsDataManager _simsdataman; // 0x513C30

#endif
