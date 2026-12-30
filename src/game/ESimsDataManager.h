#ifndef GAME_ESIMSDATAMANAGER_H
#define GAME_ESIMSDATAMANAGER_H

#pragma interface

#include "common/eastl.h"
#include "game/level/EResourceManager.h"

class ReconBuffer;

// Wii: ObjectSaveTypeTable2, the resources of the object types a save lists.
class ObjectSaveTypeTable2 : public eastl::vector<u32, eastl::allocator> {
public:
    void DoStream(ReconBuffer *buffer, int version); // 0x347250
};

// Wii: ESimsDataManager, which runs work on the data thread. Only the load's progress is
// declared: its fields start where EResourceManager's end, on both builds.
class ESimsDataManager : public EResourceManager {
public:
    int mLoading;   // 0xd38  Wii +0xD44; GetLoadProgress is -1 unless it is 1. Name ours.
    int mLoadCount; // 0xd3c  Wii +0xD48  done so far. Name ours.
    int mLoadTotal; // 0xd40  Wii +0xD4C  name ours
    int mWorkQueued;                   // 0xd44  Wii +0xD50: incWorkQueued. Name ours
    class ObjSelector *volatile mSelector; // 0xd48  the object type being loaded. Name ours
    class ObjectSaveTypeTable2 *mSaveTypes; // 0xd4c  the types a save uses. Name ours

    // What mLoading says the thread is at. Names ours.
    enum { kIdle, kPreloading, kWorking };

    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags);
    virtual ~ESimsDataManager();
    virtual EArchiveFile *GetArchiveFile(); // 0x343390

    // Wii's names.
    static bool compareID(const u32 &a, const u32 &b); // 0x3471D0  by place in the archive
    void preloadResources(class EEvent &done);         // 0x316CD8
    void preload(ObjSelector *selector);               // 0x316EF8
    void undoPreload(ObjSelector *selector);           // 0x316DF8
    void decWorkQueued();                              // 0x347420
    // Wii's name, inlined on PS2 (EGlobal::LoadSelectorData).
    void incWorkQueued()
    {
        EMutexLock lock((EMutex *)this);
        mWorkQueued++;
    }
    void FlushCommands();                              // 0x347498
    // How much of the load is done, 0 to 1, or -1 when there is none.
    f32 GetLoadProgress(); // 0x3473C0
    void QueueCASCommand(class CasSimRenderer *renderer, u32 command); // 0x317120
};

extern ESimsDataManager _simsdataman; // 0x513C30

#endif
