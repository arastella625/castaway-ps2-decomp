#include "engine/resource/ERModel.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERModel::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERModel::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERModel::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERModel::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERModel::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}
void ERModel::Refresh(EFile *file)
{
    if (file) {
        LoadModel(file);
    }
}

void *ERModel::operator new(unsigned int size)
{
    return _modelman.Alloc(size, 8);
}

void *ERModel::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERModel::New()
{
    return new ERModel;
}

void ERModel::Construct(ERModel *object)
{
    new (object) ERModel;
}

void ERModel::Destruct(ERModel *object)
{
    object->ERModel::~ERModel();
}
