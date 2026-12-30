#ifndef ENGINE_RESOURCE_ERESOURCELOADERIMPL_H
#define ENGINE_RESOURCE_ERESOURCELOADERIMPL_H

#pragma interface

#include "common/EString.h"
#include "base/core/TLinkedList.h"
#include "base/ngc/EThread.h"
#include "engine/resource/EResLoaderMsgPriQueue.h"
#include "engine/resource/EResourceLoader.h"
#include "game/level/EResourceManager.h"

// One loaded global index: a word count, then pairs of offsets from the start of the block, a
// file name's and its data's. Our name: the Wii inlines all of it.
class EResGlobalIndex {
public:
    int *mWords;       // 0x0
    const char *mBase; // 0x4

    void Set(void *data); // 0x451158
    int GetCount() const { return mWords[0]; }
    int GetOffset(int i) const; // 0x457EB8
    const char *GetText(int i) const { return mBase + GetOffset(i); }
};

// Wii: EResourceLoaderImpl, the loader and its thread. It is a thread: the destructor passes
// EThread's the base flag. PS2 vtables 0x5053A0 and, for the thread, 0x505380.
class EResourceLoaderImpl : public EResourceLoader, public EThread {
public:
    TLinkedList<EResourceManager, 0xCFC, 0xD00> mManagers; // 0x28
    bool mRunning;                // 0x30  Init sets it
    void *mIndexData[2];          // 0x34  the global index files
    EMutex mManagerMutex;         // 0x3C  guards mManagers
    EResLoaderMsgPriQueue mQueue; // 0x54
    bool mReloadsEnabled;         // 0xB8
    volatile bool mBusy;          // 0xBC  Wii 0x3E5: Main is on a command
    bool mLoadsPaused;            // 0xC0
    ESemaphore mPauseSemaphore;   // 0xC4  Main waits on it while loads are paused

    EResourceLoaderImpl();          // 0x43EC60
    virtual ~EResourceLoaderImpl(); // 0x451320
    virtual void Init();            // 0x451578
    virtual void Shutdown();        // 0x451408
    virtual void TerminateThread(); // 0x4514E8
    virtual bool IsCallingThread(); // 0x451558
    virtual void Update();          // 0x4515F0
    virtual void FlushCommandQueue(); // 0x451618
    virtual const void *AddManager(EResourceManager *manager); // 0x4516E0
    virtual void RemoveManager(EResourceManager *manager);     // 0x43ED68
    virtual EResource *Load(EResourceManager *manager, u32 id, EFile *file, u32 a, u32 b, bool c); // 0x43EE30
    virtual bool CollapseDelRef(EResourceManager *manager, u32 id); // 0x4517A0
    virtual void Unload(EResourceManager *manager, u32 id);         // 0x451958
    virtual bool IsInQueue(EResourceManager *manager, u32 id);      // 0x451880
    virtual u32 ReadData(EFile *file, void *buffer, u32 offset, u32 size, bool wait,
                         EResLoadCmdResult *result); // 0x451A20
    virtual u32 ReadData(EResourceManager *manager, void *buffer, u32 offset, u32 size, bool wait,
                         EResLoadCmdResult *result); // 0x451B90
    virtual u32 WriteData(EFile *file, void *buffer, u32 offset, u32 size, bool wait,
                          EResLoadCmdResult *result); // 0x451D48
    virtual void GetQueueStats(int &count, int &peak, int &total, int &capacity); // 0x4512C0
    virtual int GetQueuedCommandCount();                             // 0x4512E8
    virtual bool IsBusy();                                           // 0x4512F0
    virtual EResourceManager *FindResourceManager(const char *name); // 0x451EB8
    virtual void OpenFiles();                                        // 0x451F90
    virtual void CloseArchiveFile(EResourceManager *manager);        // 0x43F020
    virtual void AddRefDelRefAllResources();                         // 0x452030
    virtual bool FreeUnreferencedResources();                        // 0x452130
    virtual bool FreeOverFlowUnreferencedResources();                // 0x4520C8
    virtual bool FreeUnreferencedResources(const char *name);        // 0x43F120
    virtual int GetUnreferencedResourceCount();                      // 0x452198
    virtual int GetUnreferencedResourceCount(const char *name);      // 0x4521E8
    virtual void EnableReloads(bool enable);                         // 0x451248
    virtual void PauseLoads();                                       // 0x451250
    virtual void UnPauseLoads();                                     // 0x451260
    virtual bool AreLoadsPaused();                                   // 0x4512B8

    virtual void Main(); // 0x452378, EThread's

    void sendCommand(EResLoadCmd *command);                          // 0x4515F8
    EResourceManager *FindResourceManagerInternal(const char *name); // 0x451F38
    const void *getIndexPointer(const EString &name);                // 0x4522B0
    inline EResourceManager *FindManager(const char *name); // FindResourceManagerInternal's body. Name ours.
    void allocateGlobalIndex();                                      // 0x43F1F0
    bool ProcessMessage(u32 message);                                // 0x43F4A8
    EResource *DoLoadResource(EResourceManager *manager, u32 id, EFile *file, u32 a, u32 b); // 0x43F788
};

#endif
