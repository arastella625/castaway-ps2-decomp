#ifndef BASE_CORE_EBOUNDTREENODE_H
#define BASE_CORE_EBOUNDTREENODE_H

#pragma interface

#include "common/EBound3.h"
#include "game/level/EStorable.h"

// Wii: EBoundTreeNode, streamable (an EStorable). PS2 vtable 0x4FE770; the type-info object 0x5B80D0 is
// registered under the name "EBoundTreeNode" (0x3DF330), with New making 0x28 bytes.
class EBoundTreeNode : public EStorable {
public:
    EBound3 mBound;           // 0x04
    // Our names. Read passes the last two to EStream's own operator for an EStorable pointer and
    // the first to the one below, so their types differ.
    EBoundTreeNode *mNode;    // 0x1C
    EStorable *mFirst;        // 0x20
    EStorable *mSecond;       // 0x24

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

EStream &operator<<(EStream &stream, EBoundTreeNode *node);  // 0x3D96A8
EStream &operator>>(EStream &stream, EBoundTreeNode *&node); // 0x3D96C8
EFile &operator>>(EFile &file, EBoundTreeNode *&node);       // 0x3D9708

#endif
