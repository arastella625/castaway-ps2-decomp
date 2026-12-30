#ifndef ENGINE_RESOURCE_ERCHARACTER_H
#define ENGINE_RESOURCE_ERCHARACTER_H

#pragma interface

#include "game/level/EResource.h"
#include "base/core/EQuat.h"
#include "common/EString.h"
#include "common/EVec3.h"
#include "engine/manager/ECharacterManager.h"
#include "engine/resource/ResourceTArray.h"

// Wii: ECharacterNode, one bone. The field names are ours, from ERCharacter::Load's sizes.
class ECharacterNode {
public:
    u32 field_0x0;          // 0x00
    TArray<int, TArrayERCharacterAllocator> mChildren; // 0x04
    EVec3 field_0x10;       // 0x10
    EQuat field_0x1c;       // 0x1C
    u8 pad_0x2c[4];
    EMat4 field_0x30;       // 0x30
    EMat4 field_0x70;       // 0x70
    bool field_0xb0;        // 0xB0
    EString mName;          // 0xB4

    // Inline in the arrays' copies (ResourceTArray.cpp defines it).
    inline ECharacterNode &operator=(const ECharacterNode &other);
};

// Wii: ERCharacter, a resource. PS2 vtable 0x505A18; its type-info object 0x5B9480 is named "ERCharacter" by
// the static initializer (0x3DF330 is called with the name string). The field names are ours.
class ERCharacter : public EResource {
public:
    TArray<ECharacterNode, TArrayERCharacterAllocator> mNodes; // 0x14
    EVec3 field_0x20; // 0x20
    u32 field_0x2c;   // 0x2C
    u32 field_0x30;   // 0x30  New allocates 0x34 bytes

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
    void operator delete(void *block) { _characterman.Free(block); }
    ERCharacter();                                      // 0x450AB0
    static EStorable *New();                            // 0x450058
    static void Construct(ERCharacter *object);         // 0x450080
    static void Destruct(ERCharacter *object);          // 0x4500A8
};

#endif
