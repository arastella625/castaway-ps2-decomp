#include "base/core/EThreadMutexInline.h"
#include "game/level/EResourceManager.h"
#include "game/level/EResource.h"
#include "game/simulator/core2/TreeStack.h"
#include "engine/resource/EResourceLoader.h"
#include "base/core/EFileSystem.h"
#include "common/StringFunctions.h"
#include "game/cas/CasUtils.h"

// The class is declared in game/level/EResourceManager.h, where the generated trivial slots
// were first written; these are engine/manager code, as on Wii.

// Wii: a manager still open is shut down first. The members follow: the id map's tree, the
// resource map, the free list's mutex, the path and the lock (its destructor inlined).
EResourceManager::~EResourceManager()
{
    if (field_0x44) {
        EResourceManager::Shutdown();
    }
}

// Wii: the hook a resource's destructor calls. Empty on PS2.
void EResourceManager::ResourceDestructing(EResource *resource)
{
}

EAHeap *EResourceManager::GetHeap()
{
    return ResourceHeap();
}

int EResourceManager::MakeSpace()
{
    if (mFree.GetUnreferencedResourceCount()) {
        return mFree.MakeSpace(3);
    }
    return 0;
}

bool EResourceManager::FreeOverFlowUnreferencedResources()
{
    return mFree.MakeSpaceExceptInThisHeap(GetHeap(), 0x7FFFFF) != 0;
}

bool EResourceManager::FreeUnreferencedResources()
{
    return mFree.MakeSpace(0x7FFFFF) != 0;
}

u32 EResourceManager::GetUnreferencedResourceCount()
{
    return mFree.GetUnreferencedResourceCount();
}

void *EResourceManager::Alloc(unsigned long size, unsigned int alignment)
{
    return GetHeap()->MallocAlignedWrapper(size, alignment, 0, GetAllocationFlags());
}

void EResourceManager::Free(void *block)
{
    if (block) {
        GetHeap()->Free(block);
    }
}

// Wii: forgets every resource, the name and the loader's registration.
void EResourceManager::Shutdown()
{
    mMap.RemoveAll();
    mPath.Empty();
    if (_pResLoader) {
        _pResLoader->RemoveManager(this);
    }
    CloseArchiveFile();
    field_0x44 = 0;
}

EResource *EResourceManager::AddRefAsync(const char *name)
{
    return addRef(CalcId(name, true), 0, 0, false);
}

EResource *EResourceManager::AddRefAsync(u32 id)
{
    return addRef(id, 0, 0, false);
}
// Wii: counts one more reference under the manager's lock.
void EResourceManager::AddRef(EResource *resource)
{
    EMutexLock lock(&mMutex);
    resource->mRefCount++;
}

// Wii: the file is taken under the lock and destroyed outside it.
void EResourceManager::CloseArchiveFile()
{
    mMutex.Acquire(0xFFFFFFFF);
    EFile *file = mArchive;
    mArchive = 0;
    mMutex.Release();
    if (file) {
        _eorFileSys.Destroy(file);
    }
}

void EResourceMap::RemoveAll()
{
    if (mData) {
        MainHeap()->Free(mData);
    }
    mData = 0;
    field_0x4 = 0;
    field_0x8 = 0;
    field_0xc = 0;
    field_0x10 = 0;
}
// Wii: a resource's id is the checksum of its name; no name and "undefined" are 0.
u32 EResourceManager::CalcId(const char *name, bool a)
{
    if (name == 0) {
        return 0;
    }
    if (stricmp(name, "undefined") == 0) {
        return 0;
    }
    return EChecksum::ComputeSymbol(name, 0);
}

// Wii: a resource that is mapped but has no references is not returned.
EResource *EResourceManager::GetRef(u32 id)
{
    if (id == 0) {
        return 0;
    }
    EMutexLock lock(&mMutex);
    EResource *resource;
    if (mMap.Find(id, &resource) && resource->GetRefCount() != 0) {
        return resource;
    }
    return 0;
}
// Wii: the archive path, "DATA/" + the name cut to eight characters + ".arc", upper case.
void EResourceManager::CalcPath()
{
    mPath = mName;
    if (mPath.GetLength() > 8)
        mPath = mPath.Left(8);
    EString prefix;
    prefix = "DATA/";
    mPath = prefix + mPath + ".arc";
    mPath.MakeUpper();
}
