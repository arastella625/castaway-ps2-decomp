#ifndef ENGINE_RESOURCE_ERBINARY_H
#define ENGINE_RESOURCE_ERBINARY_H

#pragma interface

#include "game/level/EResource.h"

// Wii: ERBinary, a resource. PS2 vtable 0x505700; its type-info object 0x5B9458 is named "ERBinary" by
// the static initializer (0x3DF330 is called with the name string).
class ERBinary : public EResource {
public:
    void *mData; // 0x14  from _binaryman
    u32 mSize;   // 0x18

    static ETypeInfo m_typeInfo; // 0x5B9458

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERBinary();                         // 0x450908
    ERBinary();                                         // 0x4508C8

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    static EStorable *New();                            // 0x4507B0
    static void Construct(ERBinary *object);            // 0x4507E8
    static void Destruct(ERBinary *object);             // 0x450808

    void Deallocate();                                  // 0x450970
    // Deallocate's body, which the functions after it inline on PS2 (the destructor calls it).
    void DeallocateInline();
    void Load(EFile *file, u32 id);                     // 0x4509A8  Wii name and signature
};

#endif
