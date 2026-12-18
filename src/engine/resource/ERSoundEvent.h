#ifndef ENGINE_RESOURCE_ERSOUNDEVENT_H
#define ENGINE_RESOURCE_ERSOUNDEVENT_H

#pragma interface

#include "game/level/EResource.h"
#include "engine/manager/ESoundEventManager.h"
#include "engine/resource/ResourceTArray.h"

// Wii: ERSoundEvent, a resource. PS2 vtable 0x505790; its type-info object 0x5B95C0 is named "ERSoundEvent" by
// the static initializer (0x3DF330 is called with the name string).
class ERSoundEvent : public EResource {
public:
    // The widths are the masks Load (0x4495B0) writes each field with.
    u16 field_0x14;        // 0x14
    u32 mType : 5;         // 0x16  bits 16-20 of the word at 0x14: the cBoxX::Event type (cSoundPlayer::Update). Name ours.
    u32 field_0x16_b : 2;  //       bits 21-22
    u32 field_0x16_c : 1;  //       bit 23
    u32 field_0x16_d : 5;  //       bits 24-28
    u32 field_0x16_e : 2;  //       bits 29-30
    u32 field_0x16_f : 1;  //       bit 31
    u32 field_0x18_a : 7;  // 0x18  bits 0-6
    u32 field_0x18_b : 2;  //       bits 7-8
    u32 field_0x18_c : 1;  //       bit 9
    u8 field_0x1a;         // 0x1A
    u8 field_0x1b;         // 0x1B
    u8 field_0x1c;         // 0x1C
    // One list per hit; each names the samples the hit picks from.
    TArray<SndEvtHit, TArrayERSoundEventAllocator> mHits; // 0x20
    EResource *field_0x2c; // 0x2C

    static ETypeInfo m_typeInfo; // 0x5B95C0

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERSoundEvent();                     // 0x455C58
    virtual void Refresh(EFile *file);           // 0x455D30

    void Load(EFile *file); // 0x4495B0  Wii name and signature

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void AddRefSoundsEffects();                         // 0x455D50
    void DelRefSoundsEffectsAsync();                    // 0x455E20
    void operator delete(void *block) { g_soundeventman.Free(block); }
    void *operator new(unsigned int size);              // 0x450718
    void *operator new(unsigned int size, void *place); // 0x450748
    ERSoundEvent();                                     // 0x449500
    static EStorable *New();                            // 0x450610
    static void Construct(ERSoundEvent *object);        // 0x450638
    static void Destruct(ERSoundEvent *object);         // 0x450660
};

#endif
