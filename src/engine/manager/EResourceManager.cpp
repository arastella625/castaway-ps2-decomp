#pragma implementation "game/level/EResourceManager.h"
#include "base/core/EThreadMutexInline.h"
#include "game/level/EResourceManager.h"
#include "game/level/EResource.h"
#include "game/simulator/core2/TreeStack.h"
#include "engine/resource/EResourceLoader.h"
#include "base/core/EFileSystem.h"
#include "common/HDDThread.h"
#include "common/StringFunctions.h"
#include "game/cas/CasUtils.h"
#include "engine/core/EApp.h"
#include "base/core/EFile.h"

typedef eastl::map<u32, u32, eastl::less<u32>, eastl::allocator> IdMap;
template <>
eastl::rbtree_iterator<IdMap::value_type, IdMap::value_type *, IdMap::value_type &>::rbtree_iterator(
    const node_type *node);
template <>
IdMap::value_type *
eastl::rbtree_iterator<IdMap::value_type, IdMap::value_type *, IdMap::value_type &>::operator->() const;
template <> IdMap::iterator IdMap::base_type::find(const u32 &key);

// The class is declared in game/level/EResourceManager.h, where the generated trivial slots
// were first written; these are engine/manager code, as on Wii.

EResourceManager::EResourceManager() : mKind(0), mFree(&mMutex), mIdMap(eastl::allocator())
{
    field_0x44 = 0;
    mArchive = 0;
    field_0x48 = 0;
    field_0x50 = 0;
}

// Wii: BinarySearch, the first position in a sorted list that holds the id, or -1.
static inline int BinarySearch(u32 id, u32 *ids, int count)
{
    if (count) {
        int low = 0;
        int high = count - 1;
        while (low < high) {
            int middle = (low + high) >> 1;
            if (ids[middle] < id)
                low = middle + 1;
            else
                high = middle;
        }
        return ids[low] == id ? low : -1;
    }
    return -1;
}

// The "is it long" test is a variable of its own: without it DelRefAll's count and the short
// count share a register.
static inline int CountIds(EResourceManager::ResourceIndex *index)
{
    int count = index->mCount;
    bool isLong = count == 0;
    return isLong ? index->mLongCount : count;
}

static inline u32 *GetIds(EResourceManager::ResourceIndex *index)
{
    int start = 4;
    if (!index->mCount)
        start = 0x14;
    return (u32 *)((u8 *)index + start);
}

inline int EResourceManager::GetIdIndexInline(u32 id)
{
    ResourceIndex *index = field_0x48;
    int count = index->mCount;
    bool isLong = count == 0;
    int start = 4;
    if (isLong)
        start = 0x14;
    u32 *ids = (u32 *)((u8 *)index + start);
    return BinarySearch(id, ids, isLong ? index->mLongCount : count);
}

static inline void GetRecord(EResourceManager *manager, int index, u32 &offset, u32 &size)
{
    EResourceManager::ResourceIndex *header = manager->field_0x48;
    if (header) {
        u32 *record = (u32 *)((u8 *)GetIds(header) + manager->GetIdCount() * 4 + index * 8);
        offset = record[0];
        size = record[1];
    }
}

bool EResourceManager::LookupId(u32 id, u32 &offset, u32 &size)
{
    if (field_0x48) {
        int index = GetIdIndexInline(id);
        if (index != -1) {
            GetRecord(this, index, offset, size);
            return true;
        }
    }
    return false;
}

u32 EResourceManager::GetOffset(u32 id)
{
    u32 offset = 0;
    u32 size = 0;
    LookupId(id, offset, size);
    return offset;
}

u32 EResourceManager::GetSize(u32 id)
{
    u32 offset = 0;
    u32 size = 0;
    LookupId(id, offset, size);
    return size;
}

inline int EResourceManager::GetIdCountInline()
{
    int count = field_0x48->mCount;
    if (!count)
        count = field_0x48->mLongCount;
    return count;
}

int EResourceManager::GetIdCount()
{
    return GetIdCountInline();
}

int EResourceManager::GetIdIndex(u32 id)
{
    return GetIdIndexInline(id);
}

template <> void eastl::vector<EResourceManager::ResourceIndexRecord, eastl::allocator>::reserve(unsigned int count);
template <> void eastl::vector<EResourceManager::ResourceIndexRecord, eastl::allocator>::DoInsertValue(
    EResourceManager::ResourceIndexRecord *position, const EResourceManager::ResourceIndexRecord &value);

// Loads every resource, in the archive's order.
void EResourceManager::AddRefAll()
{
    if (field_0x48) {
        typedef eastl::vector<ResourceIndexRecord, eastl::allocator> Records;
        Records records = Records(eastl::allocator());
        int count = CountIds(field_0x48);
        records.reserve(count);
        for (int i = 0; i < count; i++) {
            ResourceIndexRecord record;
            record.field_0x0 = GetIds(field_0x48)[i];
            GetRecord(this, i, (u32 &)record.field_0x4, (u32 &)record.field_0x8);
            records.push_back(record);
        }
        eastl::sort(records.begin(), records.end(), &ResourceIndexRecord::CheckPos);
        for (int i = 0; i < count; i++)
            AddRef(records[i].field_0x0, 0, 0);
    }
}

// Wii: loads every resource and lets go of it again.
void EResourceManager::AddDelRefAll()
{
    if (field_0x48) {
        typedef eastl::vector<ResourceIndexRecord, eastl::allocator> Records;
        Records records = Records(eastl::allocator());
        int count = CountIds(field_0x48);
        records.reserve(count);
        for (int i = 0; i < count; i++) {
            ResourceIndexRecord record;
            record.field_0x0 = GetIds(field_0x48)[i];
            GetRecord(this, i, (u32 &)record.field_0x4, (u32 &)record.field_0x8);
            records.push_back(record);
        }
        eastl::sort(records.begin(), records.end(), &ResourceIndexRecord::CheckPos);
        for (int i = 0; i < count; i++) {
            AddRef(records[i].field_0x0, 0, 0);
            DelRef(records[i].field_0x0, 1);
        }
    }
}

void EResourceManager::DelRefAll()
{
    if (field_0x48) {
        int count = CountIds(field_0x48);
        for (int i = 0; i < count; i++)
            DelRef(GetIds(field_0x48)[i], 1);
    }
}

EResource *EResourceManager::GetRef(const char *name)
{
    return GetRef(CalcId(name, true));
}

u32 EResourceManager::ReadData(void *buffer, u32 offset, u32 size)
{
    return _pResLoader->ReadData(this, buffer, offset, size, true, 0);
}

void EResourceManager::DelRefAsync(const char *name, DelRefMode mode)
{
    DelRefAsync(CalcId(name, true), mode);
}

// Wii: takes a resource out of the table without touching its references.
void EResourceManager::Detach(EResource *resource)
{
    if (field_0x44) {
        mMutex.Acquire(0xFFFFFFFF);
        mMap.Remove(resource->field_0x8);
        mMutex.Release();
    }
}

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

// The archive's index, then the map's capacity and the kind, both from the name.
void EResourceManager::Init(const char *name)
{
    mName = name;
    CalcPath();
    field_0x48 = (ResourceIndex *)_pResLoader->AddManager(this);
    if (strcmp("shaders", mName) == 0) {
        mMap.SetCapacity(800, mName);
        mKind = 1;
    } else if (strcmp("textures", mName) == 0) {
        mMap.SetCapacity(800, mName);
        mKind = 2;
    } else if (strcmp("animations", mName) == 0) {
        mMap.SetCapacity(500, mName);
        mKind = 3;
    } else if (strcmp("models", mName) == 0) {
        mMap.SetCapacity(250, mName);
        mKind = 4;
    } else if (strcmp("samples", mName) == 0) {
        mMap.SetCapacity(125, mName);
        mKind = 5;
    } else if (strcmp("characters", mName) == 0) {
        mMap.SetCapacity(100, mName);
        mKind = 6;
    } else if (strcmp("datasets", mName) == 0) {
        mMap.SetCapacity(100, mName);
        mKind = 7;
    } else if (strcmp("quickdatas", mName) == 0) {
        mMap.SetCapacity(10, mName);
        mKind = 8;
    } else if (strcmp("flashes", mName) == 0) {
        mMap.SetCapacity(50, mName);
        mKind = 9;
    } else if (strcmp("emitters", mName) == 0) {
        mMap.SetCapacity(4, mName);
        mKind = 10;
    } else if (strcmp("effectsAttachments", mName) == 0) {
        mMap.SetCapacity(475, mName);
        mKind = 11;
    } else if (strcmp("effectsEmitters", mName) == 0) {
        mMap.SetCapacity(50, mName);
        mKind = 12;
    } else if (strcmp("effectsSequencers", mName) == 0) {
        mMap.SetCapacity(4, mName);
        mKind = 13;
    } else if (strcmp("fonts", mName) == 0) {
        mMap.SetCapacity(4, mName);
        mKind = 14;
    } else if (strcmp("edithtreesets", mName) == 0) {
        mMap.SetCapacity(600, mName);
        mKind = 15;
    } else if (strcmp("audiostreams", mName) == 0) {
        mMap.SetCapacity(4, mName);
        mKind = 16;
    } else if (strcmp("movies", mName) == 0) {
        mMap.SetCapacity(4, mName);
        mKind = 17;
    } else if (strcmp("binaries", mName) == 0) {
        mMap.SetCapacity(10, mName);
        mKind = 18;
    } else if (strcmp("ambientscores", mName) == 0) {
        mMap.SetCapacity(4, mName);
        mKind = 19;
    } else if (strcmp("soundtrackdatas", mName) == 0) {
        mMap.SetCapacity(4, mName);
        mKind = 20;
    } else if (strcmp("levels", mName) == 0) {
        mMap.SetCapacity(4, mName);
        mKind = 21;
    } else if (strcmp("socialanimationsets", mName) == 0) {
        mMap.SetCapacity(125, mName);
        mKind = 22;
    } else if (strcmp("soundevents", mName) == 0) {
        mMap.SetCapacity(2400, mName);
        mKind = 23;
    } else {
        mMap.SetCapacity(16, mName);
    }
    field_0x44 = 1;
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

// Wii: opens the archive until it is open, under the lock each time. Device 0 reads the HDD
// cache's copy when it is current; 0x80000000 is the other device (the disc, on PS2).
EArchiveFile *EResourceManager::GetArchiveFile()
{
    while (!mArchive) {
        EMutexLock lock(&mMutex);
        // Spelled this way the 1 is hoisted out of the loop and selected with movz, as in the
        // game; "field_0x50 != 0" and its mirror image both fold to sltu.
        int access = 0;
        if (field_0x50) {
            access = 1;
        }
        if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDTmpInitialized() && !field_0x50 &&
            g_hddThread.ArcIsCurrent(mPath.c_str())) {
            _eorFileSys.Create(mArchive, mPath.c_str(), "rb", (EFile::DeviceType)0,
                               (EFile::AccessMode)access, 0);
        } else {
            _eorFileSys.Create(mArchive, mPath.c_str(), "rb", (EFile::DeviceType)0x80000000,
                               (EFile::AccessMode)access, 0);
        }
    }
    return (EArchiveFile *)mArchive;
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

EResourceMap::EResourceMap() : mData(0), field_0x4(0), field_0x8(0), field_0xc(0), field_0x10(0)
{
}

void EResourceMap::SetCapacity(int capacity, const char *name)
{
    if (field_0x8 < capacity) {
        Entry *data = (Entry *)MainHeap()->MallocWrapper(capacity * sizeof(Entry), 0);
        if (data) {
            memcpy(data, mData, field_0x8 * sizeof(Entry));
            MainHeap()->Free(mData);
            mData = data;
            field_0x8 = capacity;
        }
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

// Wii: an id the map renames is looked up under its new id; a resource already loaded gets
// another reference (and the file skips its bytes), any other goes to the loader.
EResource *EResourceManager::addRef(u32 id, EFile *file, u32 size, bool sync)
{
    if (_pApp)
        _pApp->IsCallingThread();
    _pResLoader->AreLoadsPaused();
    if (!id)
        return 0;
    IdMap::iterator it = mIdMap.find(id);
    if (it != mIdMap.end())
        id = it->second;
    EResource *resource = 0;
    if (TryIncrementResource(id, &resource)) {
        if (size && file)
            file->Seek(size, (EFile::SeekType)1);
    } else {
        resource = _pResLoader->Load(this, id, file, 0, size, sync);
    }
    return resource;
}

// Wii: under the lock, the id goes through the id map and the resource, if loaded, loses a
// reference.
void EResourceManager::DelRef(u32 id, DelRefMode mode)
{
    EResource *resource = 0;
    EMutexLock lock(&mMutex);
    IdMap::iterator it = mIdMap.find(id);
    if (it != mIdMap.end())
        id = it->second;
    mMap.Find(id, &resource);
    if (!resource)
        return;
    DelRef(resource, mode);
}

// Wii: a load still queued is cancelled by the loader; otherwise a resource in use loses a
// reference here, and any other id is handed to the loader to unload, after the lock.
void EResourceManager::DelRefAsync(u32 id, DelRefMode mode)
{
    if (_pResLoader && _pResLoader->CollapseDelRef(this, id))
        return;
    {
        EResource *resource = 0;
        EMutexLock lock(&mMutex);
        mMap.Find(id, &resource);
        if (resource && resource->GetRefCount() && !resource->field_0xe) {
            DelRef(resource, mode);
            return;
        }
    }
    _pResLoader->Unload(this, id);
}

bool EResourceManager::PreloadResource(u32 id)
{
    if (IsLoaded(id))
        return true;
    if (!_pResLoader->IsInQueue(this, id)) {
        AddRefAsync(id);
        _pResLoader->Unload(this, id);
    }
    return IsLoaded(id);
}

bool EResourceManager::PreloadResource(const char *name)
{
    u32 id = CalcId(name, true);
    if (IsLoaded(id))
        return true;
    if (!_pResLoader->IsInQueue(this, id)) {
        AddRefAsync(id);
        _pResLoader->Unload(this, id);
    }
    return IsLoaded(id);
}

void EResourceManager::AddResource(EResource *resource, u32 id)
{
    AddResource(resource, id, false);
}

// Wii: empty in the release build.
void EResourceManager::LogResourceLoad(EResource *resource)
{
}

// Wii: a new resource is entered in the table and told its owner, id and flag; one already
// there gains a reference instead. Init runs either way, under the lock.
void EResourceManager::AddResource(EResource *resource, u32 id, bool flag)
{
    if (resource) {
        EMutexLock lock(&mMutex);
        if (!mMap.Insert(this, id, resource, mName)) {
            EResource *found;
            if (mMap.Find(id, &found))
                resource->mRefCount++;
        } else {
            resource->mManager = this;
            resource->field_0x8 = id;
            resource->field_0x10_b = flag;
        }
        resource->Init();
    }
}

EResource *EResourceManager::AddRef(u32 id, EFile *file, int a)
{
    return addRef(id, file, a, true);
}

EResource *EResourceManager::AddRef(const char *name, EFile *file, int a)
{
    return addRef(CalcId(name, true), file, a, true);
}

bool EResourceManager::IsLoaded(u32 id)
{
    EMutexLock lock(&mMutex);
    return mMap.Find(id, 0);
}

#ifdef NON_MATCHING
// 2 of 109 words differ (dr.ps1), both in the prologue: the game copies the second
// parameter (move $s1, $a2) before saving $s2, this build after. Tried: the result as bool,
// int, u32 and char, declared before or after the first store, and the id through a local.
// field_0xe being volatile is what keeps its two stores out of the call delay slots.
// Wii: a loaded resource with references just gains one. One with none is revived: on the
// loader's thread its sub-resources are counted again outside the lock (field 0xE marks it busy
// meanwhile); elsewhere it is taken off the free list and kept only if its sub-resources can be
// counted, else put back. *resource is cleared when nothing was taken.
bool EResourceManager::TryIncrementResource(u32 id, EResource **resource)
{
    bool result = false;
    *resource = 0;
    mMutex.Acquire(-1);
    if (mMap.Find(id, resource)) {
        if ((*resource)->GetRefCount() == 0) {
            if (_pResLoader->IsCallingThread()) {
                if (!(*resource)->field_0xe)
                    mFree.RemoveItem(*resource);
                result = true;
                (*resource)->field_0xe++;
                mMutex.Release();
                (*resource)->AddRefSubResources();
                mMutex.Acquire(-1);
                (*resource)->mRefCount++;
                (*resource)->field_0xe--;
            } else if (!(*resource)->field_0xe) {
                bool removed = mFree.RemoveItem(*resource);
                if ((*resource)->TryIncrementSubResources()) {
                    result = true;
                    (*resource)->mRefCount++;
                } else if (removed) {
                    mFree.AddItem(*resource);
                }
            }
        } else {
            result = true;
            (*resource)->mRefCount++;
        }
    }
    mMutex.Release();
    if (!result)
        *resource = 0;
    return result;
}
#endif

// Wii: unless the loader folds it into a queued load, the count drops under the lock. A
// resource the manager may cache goes to the free list when its last reference goes; any
// other is taken out of the table and deleted after the lock. The goto is the shape: written
// as an else-if that returns, the removal sits before the common release; the game branches
// past the release to it.
void EResourceManager::DelRef(EResource *resource, DelRefMode mode)
{
    if (_pResLoader && _pResLoader->CollapseDelRef(this, resource->field_0x8))
        return;
    if (!field_0x44)
        return;
    mMutex.Acquire(-1);
    if (resource->GetRefCount() > 0) {
        resource->mRefCount--;
        if (CanCache(resource) && mode) {
            if (resource->GetRefCount() == 0) {
                resource->DelRefSubResources();
                if (!resource->field_0xe)
                    mFree.AddItem(resource);
            }
        } else if (resource->GetRefCount() == 0) {
            goto remove;
        }
    }
    mMutex.Release();
    return;
remove:
    mMap.Remove(resource->field_0x8);
    mMutex.Release();
    resource->SafeDelete();
}

// The id map's iterator and find. addRef calls the iterator's constructor and operator-> out
// of line (0x4142A0, 0x414310) while find inlines the constructor: g++ 2.95 inlines only a body
// it has already seen, so the bodies come after addRef and before find.
template <>
inline eastl::rbtree_iterator<IdMap::value_type, IdMap::value_type *, IdMap::value_type &>::rbtree_iterator(
    const node_type *node)
    : mpNode((node_type *)node)
{
}

template <>
inline IdMap::value_type *
eastl::rbtree_iterator<IdMap::value_type, IdMap::value_type *, IdMap::value_type &>::operator->() const
{
    return &mpNode->mValue;
}

// EASTL's rbtree::find: the lowest node not less than the key, then a check that the key is
// not less than it.
template <>
IdMap::iterator IdMap::base_type::find(const u32 &key)
{
    node_type *current = (node_type *)mAnchor.mpNodeParent;
    eastl::rbtree_node_base *rangeEnd = &mAnchor;
    while (current) {
        if (!(current->mValue.first < key)) {
            rangeEnd = current;
            current = (node_type *)current->mpNodeLeft;
        } else {
            current = (node_type *)current->mpNodeRight;
        }
    }
    if (rangeEnd != &mAnchor && !(key < ((node_type *)rangeEnd)->mValue.first))
        return iterator((node_type *)rangeEnd);
    return iterator((node_type *)&mAnchor);
}

EResourceMap::~EResourceMap()
{
    RemoveAll();
}

bool EResourceMap::Insert(EResourceManager *manager, u32 id, EResource *resource, const char *name)
{
    if (field_0x4 == field_0x8) {
        int capacity = field_0x4 + field_0x4 / 2;
        if (field_0x4 < capacity) {
            Entry *data = (Entry *)MainHeap()->MallocWrapper(capacity * sizeof(Entry), 0);
            if (data) {
                memcpy((void *)data, (const void *)mData, field_0x8 * sizeof(Entry));
                MainHeap()->Free(mData);
                mData = data;
                field_0x8 = capacity;
            }
        }
        if (field_0x4 == field_0x8) {
            if (!manager->mFree.GetUnreferencedResourceCount())
                return false;
            if (manager->mFree.GetUnreferencedResourceCount())
                manager->mFree.MakeSpace(3);
        }
    }
    int index = 0;
    if (field_0x4) {
        if (mData[field_0x4 - 1].mID < id) {
            index = field_0x4;
        } else {
            index = FindIndex(id);
            if (mData[index].mID == id)
                return false;
            for (int i = field_0x4 - 1; i >= index; i--)
                mData[i + 1] = mData[i];
        }
    }
    mData[index].mID = id;
    mData[index].mResource = resource;
    if (++field_0x4 > field_0xc)
        field_0xc = field_0x4;
    if ((int)(field_0x4 - manager->mFree.GetUnreferencedResourceCount()) > field_0x10)
        field_0x10 = field_0x4 - manager->mFree.GetUnreferencedResourceCount();
    return true;
}

bool EResourceMap::Find(u32 id, EResource **resource)
{
    int index = FindIndex(id);
    if (index < field_0x4 && mData[index].mID == id) {
        if (resource)
            *resource = mData[index].mResource;
        return true;
    }
    return false;
}

#ifdef NON_MATCHING
// 17 of 60 words differ, all one swap: the game keeps `this` in $a3 and the search's low end in
// $t0, this build the other way round. Tried: an unsigned index, a copy of the index, the test
// reversed or as the success case, the search written out, and an Entry pointer.
// The resource forgets its manager, and the entries above it move down.
bool EResourceMap::Remove(u32 id)
{
    int index = FindIndex(id);
    if (mData[index].mID != id)
        return false;
    mData[index].mResource->mManager = 0;
    for (; index < field_0x4 - 1; index++)
        mData[index] = mData[index + 1];
    field_0x4--;
    mData[field_0x4].mID = 0;
    mData[field_0x4].mResource = 0;
    return true;
}
#endif

void EResourceManager::DelRef(const char *name, DelRefMode mode)
{
    DelRef(CalcId(name, true), mode);
}

bool EResourceManager::CanCache(EResource *resource)
{
    return CanCache();
}
