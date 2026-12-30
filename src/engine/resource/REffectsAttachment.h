#ifndef ENGINE_RESOURCE_REFFECTSATTACHMENT_H
#define ENGINE_RESOURCE_REFFECTSATTACHMENT_H

#pragma interface

#include "game/level/EResource.h"
#include "common/eastl.h"
#include "common/EVec3.h"

// Wii: AttachmentNode, 8 bytes, and AttachmentNodeV1, the 0x20-byte one of version 1 files.
// The fields are the ones OldLoad copies from one to the other.
struct AttachmentNode {
    s8 mFlags;     // 0x0
    s8 mBoneId;    // 0x1  negative for none
    u16 field_0x2; // 0x2  0 for a version 1 file
    u32 mEffect;   // 0x4  the effect's resource id

    static const u8 kUseEmitterPosForAlphaSort;  // 0x504C53
    static const u8 kSendEmitterPosToForeground; // 0x504C54
    s8 GetBoneId() const { return mBoneId; }
};
struct AttachmentNodeV1 {
    EVec3 field_0x0;  // 0x0
    u8 field_0xc;     // 0xC
    u8 field_0xd;     // 0xD
    u8 field_0xe[2];  // 0xE
    EVec3 field_0x10; // 0x10
    u32 field_0x1c; // 0x1C

    AttachmentNodeV1() {}
};

// Wii: REffectsAttachment, a resource. PS2 vtable 0x504E40; its type-info object 0x5B9638 is named "REffectsAttachment" by
// the static initializer (0x3DF330 is called with the name string).
class REffectsAttachment : public EResource {
public:
    eastl::vector<AttachmentNode, eastl::allocator> mNodes; // 0x14  New allocates 0x24 bytes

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
    void OldLoad(EFile *file);                          // 0x44A168  Wii name; version 1
};

#endif
