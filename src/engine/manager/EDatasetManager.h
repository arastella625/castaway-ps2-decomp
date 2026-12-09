#ifndef ENGINE_MANAGER_EDATASETMANAGER_H
#define ENGINE_MANAGER_EDATASETMANAGER_H

#pragma interface

#include "common/types.h"
#include "game/level/EResourceManager.h"
#include "engine/resource/ERDataset.h"

class EFile;
class EResource;

// Wii: EDatasetManager, the resource manager for datasets. While loading is disabled
// (m_loadEnabled clear) its lookups return 1 instead of a resource, and DelRef ignores that
// value. PS2 vtable 0x501AB8 (AddRefAsync(u32) in slot 4, AllocateAndLoadResource in 11).
class EDatasetManager : public EResourceManager {
public:
    // AllocateAndLoadResource passes these three to ERDataset::Load (Wii 0xD44-0xD4C).
    ERDataset::LoadCallback mLoadCallback; // 0xD38
    void *mLoadContext;   // 0xD3C
    int mLoadArg;         // 0xD40
    f32 mLoadProgress;    // 0xD44  SetLoadProgress

    static int m_loadEnabled; // 0x49FE5C

    virtual ~EDatasetManager();                                // 0x4112E8
    virtual EResource *AddRefAsync(u32 id);
    virtual EResource *AddRefAsync(const char *name);
    virtual bool CanCache(EResource *resource);
    virtual EResource *AllocateAndLoadResource(EFile *file, u32 id, u32 flags); // 0x4114F8

    EResource *PreloadResource(const char *name);
    // Wii: AddRef(name, file, a). CasSceneDefault::PlayClosingSequence calls it.
    EResource *AddRef(const char *name, EFile *file, int a); // 0x4113E0
    EResource *GetRef(u32 id);
    EResource *GetRef(const char *name);
    void DelRef(EResource *resource, DelRefMode mode);
    void AddRefAsyncIfNotLoaded(const char *name);
    void SetLoadProgress(f32 value);
};

// Wii: _datasetman, the one dataset manager.
extern EDatasetManager _datasetman; // 0x588A40

#endif
