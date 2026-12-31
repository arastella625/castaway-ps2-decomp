#ifndef ENGINE_RESOURCE_ERDATASET_H
#define ENGINE_RESOURCE_ERDATASET_H

#pragma interface

#include "common/types.h"
#include "game/level/EResource.h"
#include "game/level/EResourceManager.h"
#include "common/eastl.h"

class EFile;

// Wii: ERDataset, a resource that lists other resources (its sub-resources) to load with it.
// PS2 vtable 0x505540: the constructor (0x450CC8) and destructor (0x450D10) store it.
class ERDataset : public EResource {
public:
    // Wii: ResourceInfo, one sub-resource; 12 bytes (the destructor steps by 0xC). Fields
    // from AddRefSubResources, which passes the id to the manager and keeps the result.
    struct ResourceInfo {
        u32 mId;                    // 0x0
        EResourceManager *mManager; // 0x4
        EResource *mResource;       // 0x8  0 until loaded
    };

    eastl::vector<ResourceInfo, eastl::allocator> mResources; // 0x14

    static ETypeInfo m_typeInfo; // 0x5B94A8

    ERDataset();

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERDataset();
    virtual void Load(EFile &a);
    virtual void DelRefSubResources();       // 0x43DE88
    virtual void AddRefSubResources();       // 0x43DDA8
    virtual int TryIncrementSubResources();  // 0x43DFC0

    // Wii: the progress callback the dataset manager hands to Load.
    typedef bool (*LoadCallback)(u32, u32, void *, int);

    void Deallocate();
    void Load(EFile *file, u32 size, LoadCallback callback, void *context, int arg); // 0x43E0B8

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    static EStorable *New();                            // 0x450BA8
    static void Construct(ERDataset *object);           // 0x450BE0
    static void Destruct(ERDataset *object);            // 0x450C00
};

#endif
