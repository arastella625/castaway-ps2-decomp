#ifndef ENGINE_RESOURCE_ERSOUNDEVENT_H
#define ENGINE_RESOURCE_ERSOUNDEVENT_H

#pragma interface

#include "game/level/EResource.h"
#include "engine/manager/ESoundEventManager.h"

// Wii: ERSoundEvent, a resource. PS2 vtable 0x505790; its type-info object 0x5B95C0 is named "ERSoundEvent" by
// the static initializer (0x3DF330 is called with the name string). Fields not laid out yet.
class ERSoundEvent : public EResource {
public:
    u8 pad_0x14[0x2];  // 0x14  New allocates 0x30 bytes
    u16 mTypeBits;     // 0x16  bits 0-4: the cBoxX::Event type (cSoundPlayer::Update). Name ours.
    u8 pad_0x18[0x18];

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
    void *operator new(unsigned int size);              // 0x450718
    void *operator new(unsigned int size, void *place); // 0x450748
    ERSoundEvent();                                     // 0x449500
    static EStorable *New();                            // 0x450610
    static void Construct(ERSoundEvent *object);        // 0x450638
    static void Destruct(ERSoundEvent *object);         // 0x450660
};

#endif
