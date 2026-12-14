#ifndef BASE_CORE_EBOUNDTREENODE_H
#define BASE_CORE_EBOUNDTREENODE_H

#include "game/level/EStorable.h"

// Wii: EBoundTreeNode, streamable (an EStorable). PS2 vtable 0x4FE770; the type-info object 0x5B80D0 is
// registered under the name "EBoundTreeNode" (0x3DF330), with New making 0x28 bytes.
class EBoundTreeNode : public EStorable {
public:
    u8 pad_0x4[0x24]; // 0x04  New allocates 0x28 bytes

    static ETypeInfo m_typeInfo; // 0x5B80D0

    EBoundTreeNode();                                   // 0x3D9748

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~EBoundTreeNode() {}                        // 0x3D9570  out of line for the vtable
    virtual void Read(EStream &stream);                 // 0x3D9800
    virtual void Write(EStream &stream);                // 0x3D97B0

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                            // 0x3D95A0
    static void Construct(EBoundTreeNode *object);      // 0x3D95C8
    static void Destruct(EBoundTreeNode *object);       // 0x3D95E8
};

#endif
