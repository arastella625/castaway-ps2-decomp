#ifndef ENGINE_RESOURCE_REFFECTSATTACHMENT_H
#define ENGINE_RESOURCE_REFFECTSATTACHMENT_H

#pragma interface

#include "game/level/EResource.h"

// Wii: REffectsAttachment, a resource. PS2 vtable 0x504E40; its type-info object 0x5B9638 is named "REffectsAttachment" by
// the static initializer (0x3DF330 is called with the name string). Fields not laid out yet.
class REffectsAttachment : public EResource {
public:
    u8 pad_0x14[0x10]; // 0x14  New allocates 0x24 bytes

    static ETypeInfo m_typeInfo; // 0x5B9638

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~REffectsAttachment();               // 0x456678
    virtual void Refresh(EFile *file);           // 0x44A560
    REffectsAttachment();                               // 0x456610

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    static EStorable *New();                            // 0x4564F8
    static void Construct(REffectsAttachment *object);  // 0x456530
    static void Destruct(REffectsAttachment *object);   // 0x456550

    void Load(EFile *file);                             // 0x44A3F0  Wii name and signature
};

#endif
