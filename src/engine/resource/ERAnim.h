#ifndef ENGINE_RESOURCE_ERANIM_H
#define ENGINE_RESOURCE_ERANIM_H

#pragma interface

#include "game/level/EResource.h"
#include "engine/manager/EAnimManager.h"

// Wii: ERAnim, a resource. PS2 vtable 0x5058B0; its type-info object 0x5B9430 is named "ERAnim" by
// the static initializer (0x3DF330 is called with the name string). Fields not laid out yet.
class ERAnim : public EResource {
public:
    u8 pad_0x14[0x9c]; // 0x14  New allocates 0xB0 bytes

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
    ERAnim();                                           // 0x43C858
    static EStorable *New();                            // 0x4502B0
    static void Construct(ERAnim *object);              // 0x4502D8
    static void Destruct(ERAnim *object);               // 0x450300

    void Load(EFile *file);                             // 0x43D3F0  Wii name and signature
};

#endif
