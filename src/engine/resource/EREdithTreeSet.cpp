#include "game/simulator/objectdata/EdithTreeSet.h"

// SafeDelete is the key function, so the vtable is emitted here.
void EREdithTreeSet::SafeDelete()
{
    delete this;
}

const ETypeInfo *EREdithTreeSet::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EREdithTreeSet::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EREdithTreeSet::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EREdithTreeSet::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

// A tree set is never streamed: both are a debugger trap, as on Wii.
void EREdithTreeSet::Write(EStream &stream)
{
    asm volatile("break 1");
}

void EREdithTreeSet::Read(EStream &stream)
{
    asm volatile("break 1");
}

EStorable *EREdithTreeSet::New()
{
    return new EREdithTreeSet;
}

void EREdithTreeSet::Construct(EREdithTreeSet *object)
{
    new (object) EREdithTreeSet;
}

void EREdithTreeSet::Destruct(EREdithTreeSet *object)
{
    object->EREdithTreeSet::~EREdithTreeSet();
}
