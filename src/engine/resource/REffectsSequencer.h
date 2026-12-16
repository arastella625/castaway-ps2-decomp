#ifndef ENGINE_RESOURCE_REFFECTSSEQUENCER_H
#define ENGINE_RESOURCE_REFFECTSSEQUENCER_H

#pragma interface

#include "game/level/EResource.h"

// Wii: REffectsSequencer, a resource. PS2 vtable 0x504D20; its type-info object 0x5B9688 is named "REffectsSequencer" by
// the static initializer (0x3DF330 is called with the name string).
class REffectsSequencer : public EResource {
public:
    static ETypeInfo m_typeInfo; // 0x5B9688

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~REffectsSequencer();                // 0x456D08
    virtual void Refresh(EFile *file);           // 0x456EA0
    virtual void DelRefSubResources();           // 0x456DB0
    virtual void AddRefSubResources();           // 0x456DB8
    virtual int TryIncrementSubResources();      // 0x456DC0
    REffectsSequencer();                                // 0x456CB8

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    static EStorable *New();                            // 0x456BA0
    static void Construct(REffectsSequencer *object);   // 0x456BD8
    static void Destruct(REffectsSequencer *object);    // 0x456BF8

    void Deallocate();                                  // 0x456D88
    // Deallocate's body, which the functions after it inline on PS2 (the destructor calls it).
    void DeallocateInline();
    void LoadInline(EFile *file);
    void Load(EFile *file);                             // 0x456DC8  Wii name and signature
};

#endif
