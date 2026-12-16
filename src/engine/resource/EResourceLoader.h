#ifndef ENGINE_RESOURCE_ERESOURCELOADER_H
#define ENGINE_RESOURCE_ERESOURCELOADER_H

#pragma interface

#include "common/types.h"

class EResourceManager;
class EResource;
class EFile;
struct EResLoadCmdResult;

// Wii: EResourceLoader, the interface of the background loader (EResourceLoaderImpl is the
// one the game makes). The slots are Wii's order; the PS2 calls in EResourceManager::Shutdown
// (slot 9) and EDatasetManager::AddRefAsyncIfNotLoaded (slot 24) land on the names here.
class EResourceLoader {
public:
    virtual ~EResourceLoader() {}
    virtual void Init() = 0;
    virtual void Shutdown() = 0;
    virtual void TerminateThread() = 0;
    virtual bool IsCallingThread() = 0;
    virtual void Update() = 0;
    virtual void FlushCommandQueue() = 0;
    virtual const void *AddManager(EResourceManager *manager) = 0;
    virtual void RemoveManager(EResourceManager *manager) = 0;
    virtual EResource *Load(EResourceManager *manager, u32 id, EFile *file, u32 a, u32 b, bool c) = 0;
    virtual bool CollapseDelRef(EResourceManager *manager, u32 id) = 0;
    virtual void Unload(EResourceManager *manager, u32 id) = 0;
    virtual bool IsInQueue(EResourceManager *manager, u32 id) = 0;
    virtual u32 ReadData(EFile *file, void *buffer, u32 offset, u32 size, bool wait,
                         EResLoadCmdResult *result) = 0;
    virtual u32 ReadData(EResourceManager *manager, void *buffer, u32 offset, u32 size, bool wait,
                         EResLoadCmdResult *result) = 0;
    virtual u32 WriteData(EFile *file, void *buffer, u32 offset, u32 size, bool wait,
                          EResLoadCmdResult *result) = 0;
    virtual void GetQueueStats(int &count, int &peak, int &total, int &capacity) = 0;
    virtual int GetQueuedCommandCount() = 0;
    virtual bool IsBusy() = 0;
    virtual EResourceManager *FindResourceManager(const char *name) = 0;
    virtual void OpenFiles() = 0;
    virtual void CloseArchiveFile(EResourceManager *manager) = 0;
    virtual void AddRefDelRefAllResources() = 0;
    virtual bool FreeUnreferencedResources() = 0; // Wii returns whether any manager freed something
    virtual bool FreeOverFlowUnreferencedResources() = 0;
    virtual bool FreeUnreferencedResources(const char *name) = 0;
    virtual int GetUnreferencedResourceCount() = 0;
    virtual int GetUnreferencedResourceCount(const char *name) = 0;
    virtual void EnableReloads(bool enable) = 0;
    virtual void PauseLoads() = 0;
    virtual void UnPauseLoads() = 0;
    // Slot 31; EResourceManager::addRef calls it and drops the answer, as the Wii does.
    virtual bool AreLoadsPaused() = 0;
};

extern EResourceLoader *_pResLoader; // 0x5A8674

#endif
