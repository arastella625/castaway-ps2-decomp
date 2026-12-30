#ifndef ENGINE_RESOURCE_RPARTICLE_H
#define ENGINE_RESOURCE_RPARTICLE_H

#pragma interface

#include "game/level/EResource.h"
#include "engine/manager/ParticleManager.h"

// Wii: RParticle, a resource. PS2 vtable 0x504C90; its type-info object 0x5B96B0 is named "RParticle" by
// the static initializer (0x3DF330 is called with the name string).
// Stand-ins for the particle description; only what the references use is known.
struct ParticleEntry {
    // The file has the resource's id here; AddRefSubResources puts the pointer in its place.
    union {
        u32 mID;
        EResource *mResource;
    };
    u8 pad_0x4[0x80];
};
struct ParticleData {
    u8 pad_0x0[0x108];
    u32 mFlags; // 0x108  0x200000: one model; 0x2000000: a model per entry; else one shader
    u8 pad_0x10c[0x60];
    ParticleEntry mEntries[1]; // 0x16C
};

class RParticle : public EResource {
public:
    ParticleData *mData;      // 0x14  from _particleman
    int mEntryCount;          // 0x18
    EResource *mResources[8]; // 0x1C  a model or shader per entry

    static ETypeInfo m_typeInfo; // 0x5B96B0

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~RParticle();                        // 0x457150
    virtual void Refresh(EFile *file);           // 0x44AFB0
    virtual void DelRefSubResources();           // 0x457218
    virtual void AddRefSubResources();           // 0x44AA20
    virtual int TryIncrementSubResources();      // 0x44AB08

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void operator delete(void *block) { _particleman.Free(block); }
    void Deallocate();                                  // 0x4571D0
    void *operator new(unsigned int size);              // 0x457090
    void *operator new(unsigned int size, void *place); // 0x4570C0
    RParticle();                                        // 0x4570D8
    static EStorable *New();                            // 0x456F88
    static void Construct(RParticle *object);           // 0x456FB0
    static void Destruct(RParticle *object);            // 0x456FD8
};

#endif
