#ifndef ENGINE_RESOURCE_ERAMBIENTSCORE_H
#define ENGINE_RESOURCE_ERAMBIENTSCORE_H

#pragma interface

#include "game/level/EResource.h"

// Wii: ERAmbientScore, a resource. PS2 vtable 0x505820; its type-info object 0x5B9408 is named "ERAmbientScore" by
// the static initializer (0x3DF330 is called with the name string). Fields not laid out yet.
class ERAmbientScore : public EResource {
public:
    u8 pad_0x14[0x16]; // 0x14  New allocates 0x3C bytes
    u8 mVolume;        // 0x2a  percent, AmbientSoundPlayer::UpdateSoundVolume. Name ours.
    u8 pad_0x2b[0x11];

    static ETypeInfo m_typeInfo; // 0x5B9408

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERAmbientScore();                   // 0x43C438
    virtual void Refresh(EFile *file);           // 0x4505F0

    void Load(EFile *file, u32 a); // 0x43C548  Wii name and signature
    ERAmbientScore();                                   // 0x450588

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    static EStorable *New();                            // 0x450468
    static void Construct(ERAmbientScore *object);      // 0x4504A0
    static void Destruct(ERAmbientScore *object);       // 0x4504C0
};

#endif
