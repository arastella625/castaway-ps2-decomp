#include "base/core/EBoundTreeNode.h"
#include "common/eastl.h"

// SafeDelete is the key function, so the vtable is emitted here.
void EBoundTreeNode::SafeDelete()
{
    delete this;
}

const ETypeInfo *EBoundTreeNode::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EBoundTreeNode::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EBoundTreeNode::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EBoundTreeNode::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *EBoundTreeNode::New()
{
    return new EBoundTreeNode;
}

void EBoundTreeNode::Construct(EBoundTreeNode *object)
{
    new (object) EBoundTreeNode;
}

void EBoundTreeNode::Destruct(EBoundTreeNode *object)
{
    object->EBoundTreeNode::~EBoundTreeNode();
}
