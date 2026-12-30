#ifndef ENGINE_RESOURCE_ERANIM_H
#define ENGINE_RESOURCE_ERANIM_H

#pragma interface

#include "game/level/EResource.h"
#include "base/core/EBitArray.h"
#include "common/EString.h"
#include "common/EVec3.h"
#include "engine/graphics/EAnimNodeData.h"
#include "engine/graphics/EAnimSettings.h"
#include "engine/manager/EAnimManager.h"
#include "engine/resource/ResourceTArray.h"

// Wii: ERAnimBitArray, a bit array in the animation manager's heap. PS2 vtable 0x505940.
class ERAnimBitArray : public EBitArray {
public:
    virtual ~ERAnimBitArray() { Deallocate(); }       // 0x4501F8
    virtual void *AllocateMemory(unsigned long size); // 0x450260
    virtual void FreeMemory(void *memory);            // 0x450288
};

// Wii: EAnimNote, something that happens at a point of an animation. Type 5 names a sound event.
struct EAnimNote {
    u32 field_0x0; // 0x0  when, an integer: CasSimRenderer::processEvents starts a sound 400 early
    int mType;     // 0x4
    EString mName; // 0x8
};

// Wii name. ProcessEvents reads only when it happens.
struct EAnimEvent {
    EMat4 field_0x0; // 0x00
    int field_0x40;  // 0x40
    int mFrame;      // 0x44
    int field_0x48;  // 0x48
    int field_0x4c;  // 0x4C
};

// Wii: ERAnim, a resource. PS2 vtable 0x5058B0; its type-info object 0x5B9430 is named "ERAnim" by
// the static initializer (0x3DF330 is called with the name string). The field names are ours.
class ERAnim : public EResource {
public:
    u32 field_0x14;       // 0x14
    int field_0x18;       // 0x18  how many frames (EAnimController::GetTrackFrameCount)
    EVec3 field_0x1c;     // 0x1C
    EVec3 field_0x28;     // 0x28
    TArray<EAnimNodeDataPos, TArrayERAnimAllocator> mNodes;                       // 0x34
    TArray<EMorphWeightChannelNodeDataPos, TArrayERAnimAllocator> mMorphChannels; // 0x40
    u32 field_0x4c;       // 0x4C
    TArray<f32, TArrayERAnimAllocator> field_0x50;    // 0x50
    ERAnimBitArray mBits; // 0x5C
    EAnimSettings mSettings; // 0x70
    TArray<EAnimNote, TArrayERAnimAllocator> mNotes;  // 0x98
    TArray<EAnimEvent, TArrayERAnimAllocator> mEvents; // 0xA4  New allocates 0xB0 bytes

    static long m_allocatedAnims; // 0x4A4170  Wii name

    static ETypeInfo m_typeInfo; // 0x5B9430

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERAnim();                           // 0x43C9A0
    virtual void Refresh(EFile *file);           // 0x450790

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void *operator new(unsigned int size);              // 0x4503B8
    void *operator new(unsigned int size, void *place); // 0x4503E8
    void operator delete(void *block) { _animman.Free(block); }
    ERAnim();                                           // 0x43C858
    static EStorable *New();                            // 0x4502B0
    static void Construct(ERAnim *object);              // 0x4502D8
    static void Destruct(ERAnim *object);               // 0x450300

    void Load(EFile *file);                             // 0x43D3F0  Wii name and signature
    void LoadFromFile(EFile *file, u32 version);        // 0x43CFC8  Wii name and signature
    void OldLoadFromFile(EFile *file, u32 version);     // 0x43D5A8  name ours
    void OldLoad(EFile *file);                          // 0x43D988  Wii name and signature
};

#endif
