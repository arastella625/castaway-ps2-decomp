#include "engine/resource/ERDataset.h"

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
