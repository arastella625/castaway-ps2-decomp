#include "base/core/EBoundTreeNode.h"
#include "base/core/EFile.h"
#include "base/core/EStream.h"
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

EStream &operator<<(EStream &stream, EBoundTreeNode *node)
{
    return stream << (EStorable *)node;
}

static inline EStream &ReadNode(EStream &stream, EBoundTreeNode *&node)
{
    EStorable *object;
    stream >> object;
    node = (EBoundTreeNode *)object;
    return stream;
}

EStream &operator>>(EStream &stream, EBoundTreeNode *&node)
{
    return ReadNode(stream, node);
}

EFile &operator>>(EFile &file, EBoundTreeNode *&node)
{
    EStorable *object;
    file >> object;
    node = (EBoundTreeNode *)object;
    return file;
}

EBoundTreeNode::EBoundTreeNode()
{
    mBound.mMin = mBound.mMax = EVec3(0.0f);
    mNode = 0;
    mFirst = mSecond = 0;
}

void EBoundTreeNode::Write(EStream &stream)
{
    stream << mBound << (EStorable *)mNode << mFirst << mSecond;
}

// Nothing is read for a file version other than 0.
void EBoundTreeNode::Read(EStream &stream)
{
    if (m_typeInfo.mNoName == 0)
        ReadNode(stream >> mBound, mNode) >> mFirst >> mSecond;
}
