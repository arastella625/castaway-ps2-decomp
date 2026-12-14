#ifndef ENGINE_RESOURCE_ERCHARACTER_H
#define ENGINE_RESOURCE_ERCHARACTER_H

#pragma interface

#include "game/level/EResource.h"
#include "engine/manager/ECharacterManager.h"

// Wii: ERCharacter, a resource. PS2 vtable 0x505A18; its type-info object 0x5B9480 is named "ERCharacter" by
// the static initializer (0x3DF330 is called with the name string). Fields not laid out yet.
class ERCharacter : public EResource {
public:
    u8 pad_0x14[0x20]; // 0x14  New allocates 0x34 bytes

    static ETypeInfo m_typeInfo; // 0x5B9480

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERCharacter();                      // 0x450AF0
    virtual void Load(EFile &file);              // 0x43DA40
    virtual void Refresh(EFile *file);           // 0x450B58

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void *operator new(unsigned int size);              // 0x450160
    void *operator new(unsigned int size, void *place); // 0x450190
    ERCharacter();                                      // 0x450AB0
    static EStorable *New();                            // 0x450058
    static void Construct(ERCharacter *object);         // 0x450080
    static void Destruct(ERCharacter *object);          // 0x4500A8
};

#endif
