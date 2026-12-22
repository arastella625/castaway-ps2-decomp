#ifndef ENGINE_RESOURCE_ERANIM_H
#define ENGINE_RESOURCE_ERANIM_H

#pragma interface

#include "game/level/EResource.h"
#include "base/core/EBitArray.h"
#include "common/EString.h"
#include "common/EVec3.h"
#include "engine/graphics/EAnimNodeData.h"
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

// Wii name. Only its size is known.
struct EAnimEvent {
    u8 field_0x0[4];
};

// What ERAnim keeps from 0x70: our name. The fields are named by their offsets.
struct EAnimSettings {
    f32 field_0x0;   // 0x00
    f32 field_0x4;   // 0x04
    int field_0x8;   // 0x08
    int field_0xc;   // 0x0C
    u8 field_0x10;   // 0x10
    u8 field_0x11;   // 0x11
    u8 field_0x12;   // 0x12
    u32 field_0x14;  // 0x14
    u32 field_0x18;  // 0x18
    f32 field_0x1c;  // 0x1C
    f32 field_0x20;  // 0x20
    f32 field_0x24;  // 0x24

    EAnimSettings();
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
};

#endif
