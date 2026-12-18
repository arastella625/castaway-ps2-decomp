#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "engine/resource/REffectsSequencer.h"

// SafeDelete is the key function, so the vtable is emitted here.
void REffectsSequencer::SafeDelete()
{
    delete this;
}

const ETypeInfo *REffectsSequencer::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *REffectsSequencer::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 REffectsSequencer::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 REffectsSequencer::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}
void REffectsSequencer::DelRefSubResources()
{
}

void REffectsSequencer::AddRefSubResources()
{
}

int REffectsSequencer::TryIncrementSubResources()
{
    return 1;
}

EStorable *REffectsSequencer::New()
{
    return new REffectsSequencer;
}

void REffectsSequencer::Construct(REffectsSequencer *object)
{
    new (object) REffectsSequencer;
}

void REffectsSequencer::Destruct(REffectsSequencer *object)
{
    object->REffectsSequencer::~REffectsSequencer();
}

REffectsSequencer::REffectsSequencer()
{
}

REffectsSequencer::~REffectsSequencer()
{
    Deallocate();
}

inline void REffectsSequencer::DeallocateInline()
{
    DelRefSubResources();
}

void REffectsSequencer::Deallocate()
{
    DeallocateInline();
}

// 'ESEQ' version 1, a header with nothing behind it.
inline void REffectsSequencer::LoadInline(EFile *file)
{
    DeallocateInline();
    if (file) {
        EDataHeader header;
        if (!header.Read(*file, 0x45534551, 1, 1))
            return;
        header.GetName();
        field_0x10_a = header.field_0x10;
        AddRefSubResources();
    }
}

void REffectsSequencer::Load(EFile *file)
{
    LoadInline(file);
}

void REffectsSequencer::Refresh(EFile *file)
{
    if (file) {
        DeallocateInline();
        LoadInline(file);
    }
}
