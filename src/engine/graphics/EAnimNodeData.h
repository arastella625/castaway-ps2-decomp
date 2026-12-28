#ifndef ENGINE_GRAPHICS_EANIMNODEDATA_H
#define ENGINE_GRAPHICS_EANIMNODEDATA_H

#include "game/level/EStorable.h"

// Wii: EAnimNodeDataPos, streamable (an EStorable). PS2 vtable 0x501150; the type-info object 0x5B9368 is
// registered under the name "EAnimNodeDataPos" (0x3DF330), with New making 0x24 bytes.
class EAnimNodeDataPos : public EStorable {
public:
    // Where each part of the node's motion is: 0 for none, an index into ERAnim::field_0x50 for a
    // constant, or minus the bit in ERAnim::mBits where a compressed track starts.
    int mRotation;    // 0x04
    int field_0x8;    // 0x08
    int field_0xc;    // 0x0c
    int mVisible;     // 0x10
    int field_0x14;   // 0x14
    int field_0x18;   // 0x18
    int field_0x1c;   // 0x1c
    int field_0x20;   // 0x20  New allocates 0x24 bytes

    static ETypeInfo m_typeInfo; // 0x5B9368

    EAnimNodeDataPos();                                 // 0x40C738

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~EAnimNodeDataPos() {}                      // 0x40CC48  out of line for the vtable

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                            // 0x4031C0
    static void Construct(EAnimNodeDataPos *object);    // 0x4031E8
    static void Destruct(EAnimNodeDataPos *object);     // 0x403208
};

// Wii: EMorphWeightChannelNodeDataPos, streamable (an EStorable). PS2 vtable 0x5010F8; the type-info object 0x5B93E0 is
// registered under the name "EMorphWeightChannelNodeDataPos" (0x3DF330), with New making 0x8 bytes.
class EMorphWeightChannelNodeDataPos : public EStorable {
public:
    int mWeight; // 0x04  as EAnimNodeDataPos's fields. New allocates 0x8 bytes

    static ETypeInfo m_typeInfo; // 0x5B93E0

    EMorphWeightChannelNodeDataPos();                   // 0x40C750

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~EMorphWeightChannelNodeDataPos() {}        // 0x40CCF0  out of line for the vtable

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                            // 0x403218
    static void Construct(EMorphWeightChannelNodeDataPos *object);// 0x403240
    static void Destruct(EMorphWeightChannelNodeDataPos *object);// 0x403260
};

#endif
