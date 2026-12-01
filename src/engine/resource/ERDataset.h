#ifndef ENGINE_RESOURCE_ERDATASET_H
#define ENGINE_RESOURCE_ERDATASET_H

#pragma interface

#include "common/types.h"
#include "game/level/EResource.h"

class EFile;

// Wii: ERDataset, a resource that lists other resources (its sub-resources) to load with it.
// PS2 vtable 0x505540: the constructor (0x450CC8) and destructor (0x450D10) store it.
class ERDataset : public EResource {
public:
    // Wii: eastl::vector<ERDataset::ResourceInfo>, 12-byte entries; the destructor walks it.
    void *mInfoBegin; // 0x14
    void *mInfoEnd;   // 0x18
    void *mInfoCap;   // 0x1C

    static ETypeInfo m_typeInfo; // 0x5B94A8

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
};

#endif
