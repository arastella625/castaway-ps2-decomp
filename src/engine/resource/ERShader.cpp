#include "engine/graphics/ERShader.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERShader::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERShader::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERShader::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERShader::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERShader::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

// Wii: a clone forgets the manager that owns the original.
void ERShader::DetachClone()
{
    if (mManager) {
        mManager = 0;
    }
}

void *ERShader::operator new(unsigned int size)
{
    return _shaderman.Alloc(size, 8);
}

void *ERShader::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERShader::New()
{
    return new ERShader;
}

void ERShader::Construct(ERShader *object)
{
    new (object) ERShader;
}

void ERShader::Destruct(ERShader *object)
{
    object->ERShader::~ERShader();
}
