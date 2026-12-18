#ifndef ENGINE_RESOURCE_ERFLASH_H
#define ENGINE_RESOURCE_ERFLASH_H

#pragma interface

#include "game/level/EResource.h"
#include "engine/manager/EFlashManager.h"

// Wii: ERFlash, a resource. PS2 vtable 0x505230; its type-info object 0x5B94F8 is named "ERFlash" by
// the static initializer (0x3DF330 is called with the name string).
class FlashBigFile;

class ERFlash : public EResource {
public:
    FlashBigFile *mBigFile; // 0x14

    static ETypeInfo m_typeInfo; // 0x5B94F8

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERFlash();                          // 0x452EA0

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void operator delete(void *block) { _flashman.Free(block); }
    void *operator new(unsigned int size);              // 0x452CC0
    void *operator new(unsigned int size, void *place); // 0x452CF0
    ERFlash();                                          // 0x452E50
    static EStorable *New();                            // 0x452BB8
    static void Construct(ERFlash *object);             // 0x452BE0
    static void Destruct(ERFlash *object);              // 0x452C08

    void Deallocate();                                  // 0x452F20
    // Deallocate's body, which the functions after it inline on PS2 (the destructor calls it).
    void DeallocateInline();
    // Takes the archive out of the resource, which leaves its manager.
    FlashBigFile *GetFlashBigData();                    // 0x453030
    void Load(EFile *file, u32 id);                     // 0x452F58  Wii name and signature
};

#endif
