#ifndef GAME_LEVEL_ERESOURCE_H
#define GAME_LEVEL_ERESOURCE_H

#include "common/types.h"
#include "game/level/EStorable.h"
#include "game/simulator/core2/TreeStack.h"

class EFile;
class EResourceManager;

// Wii: EResource, a reference-counted asset that a resource manager loads and frees.
// EStorable has no fields, so the offsets are the Wii's (from its constructor).
// PS2 vtable 0x505C08: the constructor (0x452410) and destructor (0x452460) store it.
class EResource : public EStorable {
public:
    EResourceManager *mManager; // 0x04  the manager that owns it; 0 for a free-standing one
    int field_0x8;              // 0x08  Wii: GetResId (EHouse's constructor)
    volatile s16 mRefCount;     // 0x0C  starts at 1; DelRef reloads it after the store (Wii too)
    volatile u16 field_0xe;     // 0x0E  unsigned (DelRefAsync tests it with lhu) and volatile
                                //       (TryIncrementResource keeps its stores out of delay slots)
    u32 field_0x10_a : 24;      // 0x10  bits 0-23
    u32 field_0x10_b : 1;       //       bit 24, set by the constructor
    u32 field_0x10_c : 7;       //       bits 25-31

    static ETypeInfo m_typeInfo; // 0x5B8120

    // Wii: resources allocate from the main heap (0x44FC80 is this operator new).
    void *operator new(unsigned int size) { return MainHeap()->MallocWrapper(size, 0); }
    void operator delete(void *block) { MainHeap()->Free(block); }
    // Construct builds a resource in place (engine/resource, the type-info callbacks).
    void *operator new(unsigned int size, void *place) { return place; }

    EResource();
    // Wii: an 8-byte function returning "N/A"; the PS2 GetInstName functions inline it.
    const char *GetResName() const { return "N/A"; }

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~EResource();
    virtual void Read(EStream &stream);
    virtual void Write(EStream &stream);
    virtual void Load(EFile &file);
    virtual bool IsSafeToDelete();
    virtual void Init();
    virtual void Refresh(EFile *a);
    virtual void DelRefSubResources();
    virtual void AddRefSubResources();
    virtual int TryIncrementSubResources();
    virtual void DetachClone();

    void DelRef();
    // Wii: GetResId__9EResourceCFv; inlined on PS2.
    u32 GetResId() const { return field_0x8; }
    void AddRef(); // 0x452638  through the manager when it has one, else the count at +0xC
    void Detach(); // 0x452618  Wii: hands itself to its manager
    int GetRefCount() const { return mRefCount; }
};

// Drops a reference and clears the pointer. The do-while is evidence, not style: it aligns the
// label after it, which puts the game's nop before IconItem::ReleaseShader's epilogue.
#define RESOURCE_DELREF(p) \
    do { \
        if (p) { \
            (p)->DelRef(); \
            (p) = 0; \
        } \
    } while (0)

#endif
