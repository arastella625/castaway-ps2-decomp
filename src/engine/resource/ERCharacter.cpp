#include "engine/resource/ERCharacter.h"
#include "base/core/EContainerStream.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERCharacter::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERCharacter::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERCharacter::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERCharacter::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERCharacter::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}
void ERCharacter::Refresh(EFile *file)
{
    if (file) {
        Load(*file);
    }
}

void *ERCharacter::operator new(unsigned int size)
{
    return _characterman.Alloc(size, 8);
}

void *ERCharacter::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERCharacter::New()
{
    return new ERCharacter;
}

void ERCharacter::Construct(ERCharacter *object)
{
    new (object) ERCharacter;
}

void ERCharacter::Destruct(ERCharacter *object)
{
    object->ERCharacter::~ERCharacter();
}

ERCharacter::ERCharacter()
{
}

ERCharacter::~ERCharacter()
{
}

// Our guess at how the original read these: one inlined operator for each type.
static inline EFile &operator>>(EFile &file, bool &value)
{
    u8 byte;
    file.Read(&byte, 1);
    value = byte;
    return file;
}

static inline EFile &operator>>(EFile &file, int &value)
{
    file.Read(&value, 4);
    return file;
}

static inline EFile &operator>>(EFile &file, ECharacterNode &node)
{
    file >> node.field_0x0;
    file >> node.mChildren;
    file.Read(&node.field_0x10, sizeof(node.field_0x10));
    file.Read(&node.field_0x1c, sizeof(node.field_0x1c));
    file >> node.field_0xb0;
    file.Read(&node.field_0x30, sizeof(node.field_0x30));
    file.Read(&node.field_0x70, sizeof(node.field_0x70));
    file >> node.mName;
    return file;
}

void ERCharacter::Load(EFile &file)
{
    EDataHeader header;
    if (header.Read(file, 'CHRC', 9, 9)) {
        header.GetName();
    } else {
        EString name;
        file >> name;
    }
    file >> mNodes;
    file.Read(&field_0x20, sizeof(field_0x20));
    file.Read(&field_0x2c, 4);
    file.Read(&field_0x30, 4);
}
