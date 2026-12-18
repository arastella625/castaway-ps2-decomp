#include "engine/resource/REffectsAttachment.h"
#include "base/core/EDataHeader.h"
#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "base/core/EFile.h"

// SafeDelete is the key function, so the vtable is emitted here.
void REffectsAttachment::SafeDelete()
{
    delete this;
}

const ETypeInfo *REffectsAttachment::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *REffectsAttachment::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 REffectsAttachment::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 REffectsAttachment::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *REffectsAttachment::New()
{
    return new REffectsAttachment;
}

void REffectsAttachment::Construct(REffectsAttachment *object)
{
    new (object) REffectsAttachment;
}

void REffectsAttachment::Destruct(REffectsAttachment *object)
{
    object->REffectsAttachment::~REffectsAttachment();
}

REffectsAttachment::REffectsAttachment() : mNodes(eastl::allocator())
{
}

REffectsAttachment::~REffectsAttachment()
{
}

// A version 1 file has 0x20 bytes for each node; four of the fields are kept.
void REffectsAttachment::OldLoad(EFile *file)
{
    if (!file)
        return;
    EDataHeader header;
    if (!header.Read(*file, 0x45415443, 1, 1))
        return;
    header.GetName();
    u32 size = header.field_0x10;
    field_0x10_a = size;
    if (size) {
        eastl::vector<AttachmentNodeV1, eastl::allocator> nodes(eastl::allocator(0));
        nodes.resize(size / sizeof(AttachmentNodeV1));
        file->Read(nodes.begin(), header.field_0x10);
        mNodes.resize(nodes.size());
        for (int i = 0; i < (int)nodes.size(); i++) {
            mNodes[i].field_0x1 = nodes[i].field_0xd;
            mNodes[i].field_0x4 = nodes[i].field_0x1c;
            mNodes[i].field_0x0 = nodes[i].field_0xc;
            mNodes[i].field_0x2 = 0;
        }
    }
}

// 'EATC' version 2, or an older file.
void REffectsAttachment::Load(EFile *file)
{
    if (!file)
        return;
    EDataHeader header;
    if (!header.Read(*file, 0x45415443, 2, 2)) {
        OldLoad(file);
        return;
    }
    header.GetName();
    u32 size = header.field_0x10;
    field_0x10_a = size;
    if (size) {
        mNodes.resize(size / sizeof(AttachmentNode));
        file->Read(mNodes.begin(), header.field_0x10);
    }
}

void REffectsAttachment::Refresh(EFile *file)
{
    if (!file)
        return;
    typedef eastl::vector<AttachmentNode, eastl::allocator> NodeList;
    (NodeList(eastl::allocator(0))).swap(mNodes);
    Load(file);
}
