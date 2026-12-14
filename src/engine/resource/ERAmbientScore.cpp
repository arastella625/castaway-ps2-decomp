#include "engine/resource/ERAmbientScore.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERAmbientScore::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERAmbientScore::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERAmbientScore::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERAmbientScore::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERAmbientScore::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}
void ERAmbientScore::Refresh(EFile *file)
{
    if (file) {
        Load(file, 0);
    }
}

EStorable *ERAmbientScore::New()
{
    return new ERAmbientScore;
}

void ERAmbientScore::Construct(ERAmbientScore *object)
{
    new (object) ERAmbientScore;
}

void ERAmbientScore::Destruct(ERAmbientScore *object)
{
    object->ERAmbientScore::~ERAmbientScore();
}
