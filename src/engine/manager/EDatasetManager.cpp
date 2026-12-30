#include "engine/manager/EResourceManagerInline.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/resource/EResourceLoader.h"

// Wii: this override checks m_loadEnabled; PS2's only forwards.
EResource *EDatasetManager::AddRefAsync(u32 id)
{
    return EResourceManager::AddRefAsync(id);
}

EResource *EDatasetManager::AddRefAsync(const char *name)
{
    if (!m_loadEnabled) {
        return (EResource *)1;
    }
    return EResourceManager::AddRefAsync(name);
}

bool EDatasetManager::CanCache(EResource *a)
{
    return true;
}

// Wii: 0 and the disabled-loading marker 1 are not resources.
void EDatasetManager::DelRef(EResource *resource, DelRefMode mode)
{
    if (resource == 0) {
        return;
    }
    if (resource == (EResource *)1) {
        return;
    }
    EResourceManager::DelRef(resource, mode);
}

void EDatasetManager::SetLoadProgress(f32 value)
{
    mLoadProgress = value;
}

bool EDatasetManager::PreloadResource(const char *name)
{
    if (!m_loadEnabled) {
        return true;
    }
    return EResourceManager::PreloadResource(name);
}

EResource *EDatasetManager::GetRef(const char *name)
{
    return GetRef(CalcId(name, true));
}

EResource *EDatasetManager::GetRef(u32 id)
{
    if (!m_loadEnabled) {
        return (EResource *)1;
    }
    return EResourceManager::GetRef(id);
}

// Wii tests the new block for null before constructing; PS2's operator new is not checked.
EResource *EDatasetManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    ERDataset *dataset = new ERDataset;
    dataset->field_0x8 = flags;
    dataset->Load(file, id, mLoadCallback, mLoadContext, mLoadArg);
    return dataset;
}

// Wii: before an asynchronous load, the loader frees what nothing references.
void EDatasetManager::AddRefAsyncIfNotLoaded(const char *name)
{
    if (!GetRef(name)) {
        _pResLoader->FreeUnreferencedResources();
        AddRefAsync(name);
    }
}
// The destructor is the key function, so the vtable is emitted here.
EDatasetManager::~EDatasetManager()
{
}

// The file and the third argument are ignored.
EResource *EDatasetManager::AddRef(const char *name, EFile *file, int a)
{
    if (!m_loadEnabled)
        return (EResource *)1;
    return EResourceManager::AddRef(name, 0, 0);
}
