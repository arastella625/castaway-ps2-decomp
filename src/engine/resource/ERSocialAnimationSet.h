#ifndef ENGINE_RESOURCE_ERSOCIALANIMATIONSET_H
#define ENGINE_RESOURCE_ERSOCIALANIMATIONSET_H

#pragma interface

#include "game/level/EResource.h"

// Wii: ERSocialAnimationSet, a resource. PS2 vtable 0x504F60; its type-info object 0x5B9598 is named "ERSocialAnimationSet" by
// the static initializer (0x3DF330 is called with the name string). Fields not laid out yet.
class ERSocialAnimationSet : public EResource {
public:
    u8 pad_0x14[0x10]; // 0x14  New allocates 0x24 bytes

    static ETypeInfo m_typeInfo; // 0x5B9598

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERSocialAnimationSet();             // 0x455A70
    ERSocialAnimationSet();                             // 0x455A08

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    static EStorable *New();                            // 0x4558F0
    static void Construct(ERSocialAnimationSet *object); // 0x455928
    static void Destruct(ERSocialAnimationSet *object); // 0x455948

    void Load(EFile *file);                             // 0x449380  Wii name and signature
};

#endif
