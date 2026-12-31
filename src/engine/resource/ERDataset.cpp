#include "engine/resource/ERDataset.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/resource/EResourceLoader.h"

void ERDataset::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERDataset::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERDataset::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERDataset::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERDataset::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void ERDataset::Load(EFile &a)
{
}

// Wii: drops every loaded sub-resource, through its manager unless that manager is of kind 9
// or 4, whose resources drop themselves. The three counters PS2 steps by 12 are the three
// separate mResources[i] below.
void ERDataset::DelRefSubResources()
{
    for (u32 i = 0; i < mResources.size(); i++) {
        if (mResources[i].mResource) {
            EResourceManager *manager = mResources[i].mManager;
            if (manager && manager->mKind != 9 && manager->mKind != 4) {
                manager->DelRef(mResources[i].mId, 1);
            } else {
                mResources[i].mResource->DelRef();
            }
            mResources[i].mResource = 0;
        }
    }
}

// Wii: loads each sub-resource that has a manager and an id but no resource yet.
void ERDataset::AddRefSubResources()
{
    for (u32 i = 0; i < mResources.size(); i++) {
        ResourceInfo &info = mResources[i];
        if (!info.mResource && info.mManager && info.mId)
            info.mResource = info.mManager->AddRef(info.mId, 0, 0);
    }
}

// Wii: takes a reference on every sub-resource that is already loaded. If one is not, the
// references taken so far are dropped and the dataset is not ready.
int ERDataset::TryIncrementSubResources()
{
    for (u32 i = 0; i < mResources.size(); i++) {
        ResourceInfo &info = mResources[i];
        if (!info.mResource && info.mManager && info.mId) {
            if (!info.mManager->TryIncrementResource(info.mId, &info.mResource)) {
                DelRefSubResources();
                return 0;
            }
        }
    }
    return 1;
}

// EASTL's vector constructor takes its allocator by reference to a default-constructed
// temporary, which is the frame's 16 bytes of locals.
ERDataset::ERDataset() : mResources(eastl::allocator())
{
}

#ifdef NON_MATCHING
// Wii: drops the sub-resources, then frees the list by swapping it with an empty one.
// 11 of 37 words differ, all register choice around the DelRefSubResources call (the game
// takes the vptr in v0 and the function in a1). Declaring DelRefSubResources as returning
// int brings it to 4 words; long changes nothing more. The frame and the swap are right.
void ERDataset::Deallocate()
{
    DelRefSubResources();
    typedef eastl::vector<ResourceInfo, eastl::allocator> ResourceList;
    (ResourceList(eastl::allocator("ERDataset"))).swap(mResources);
}
#endif

ERDataset::~ERDataset()
{
    Deallocate();
}

EStorable *ERDataset::New()
{
    return new ERDataset;
}

void ERDataset::Construct(ERDataset *object)
{
    new (object) ERDataset;
}

void ERDataset::Destruct(ERDataset *object)
{
    object->ERDataset::~ERDataset();
}

// 'DTST' version 10. After a name and a count, each entry is the name of a manager, the resource's
// id, its size and how many bytes of notes follow. The callback says whether to load the resource;
// a resource that isn't loaded is skipped, and its bytes with it.
void ERDataset::Load(EFile *file, u32 size, LoadCallback callback, void *context, int arg)
{
    int start = file->Tell();
    EDataHeader header;
    if (!header.Read(*file, 0x44545354, 10, 10))
        return;
    header.GetName();
    field_0x10_a = header.field_0x10;
    _datasetman.SetLoadProgress(0.0f);
    Deallocate();
    char name[0x40];
    file->Read(name, sizeof(name));
    int count;
    file->Read(&count, sizeof(count));
    mResources.reserve(count);
    for (int i = 0; i < count; i++) {
        char managerName[0x20];
        if (file->Read(managerName, sizeof(managerName)) != sizeof(managerName) || !managerName[0])
            break;
        EResourceManager *manager = _pResLoader->FindResourceManager(managerName);
        if (!manager) {
            u32 id;
            int bytes;
            int notes;
            file->Read(&id, sizeof(id));
            file->Read(&bytes, sizeof(bytes));
            file->Read(&notes, sizeof(notes));
            if (notes)
                file->Seek(notes, EFile::SeekType_Current);
            file->Seek(bytes, EFile::SeekType_Current);
            continue;
        }
        int read = file->Tell() - start;
        _datasetman.SetLoadProgress((f32)read / (f32)size);
        u32 id;
        int bytes;
        int notes;
        file->Read(&id, sizeof(id));
        file->Read(&bytes, sizeof(bytes));
        file->Read(&notes, sizeof(notes));
        if (notes)
            file->Seek(notes, EFile::SeekType_Current);
        if (callback && !callback(GetResId(), id, context, arg)) {
            file->Seek(bytes, EFile::SeekType_Current);
            continue;
        }
        EResource *resource = manager->AddRef(id, file, bytes);
        if (resource) {
            ResourceInfo info;
            info.mId = id;
            info.mManager = manager;
            info.mResource = resource;
            mResources.push_back(info);
        }
    }
    _datasetman.SetLoadProgress(-1.0f);
}
