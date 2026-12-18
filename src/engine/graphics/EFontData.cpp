#include "engine/graphics/EFontData.h"
#include "common/eastl.h"

EStorable *EFontCharacter::New()
{
    return new EFontCharacter;
}

void EFontCharacter::Construct(EFontCharacter *object)
{
    new (object) EFontCharacter;
}

void EFontCharacter::Destruct(EFontCharacter *object)
{
    object->EFontCharacter::~EFontCharacter();
}

// SafeDelete is the key function, so the vtable is emitted here.
void EFontPage::SafeDelete()
{
    delete this;
}

const ETypeInfo *EFontPage::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EFontPage::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EFontPage::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EFontPage::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *EFontPage::New()
{
    return new EFontPage;
}

void EFontPage::Construct(EFontPage *object)
{
    new (object) EFontPage;
}

void EFontPage::Destruct(EFontPage *object)
{
    object->EFontPage::~EFontPage();
}

// SafeDelete is the key function, so the vtable is emitted here.
void EFontSize::SafeDelete()
{
    delete this;
}

const ETypeInfo *EFontSize::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EFontSize::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EFontSize::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EFontSize::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *EFontSize::New()
{
    return new EFontSize;
}

void EFontSize::Construct(EFontSize *object)
{
    new (object) EFontSize;
}

void EFontSize::Destruct(EFontSize *object)
{
    object->EFontSize::~EFontSize();
}

// SafeDelete is the key function, so the vtable is emitted here.
void EFontData::SafeDelete()
{
    delete this;
}

const ETypeInfo *EFontData::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EFontData::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EFontData::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EFontData::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

EStorable *EFontData::New()
{
    return new EFontData;
}

void EFontData::Construct(EFontData *object)
{
    new (object) EFontData;
}

void EFontData::Destruct(EFontData *object)
{
    object->EFontData::~EFontData();
}

void EFontCharacter::Write(EStream &stream)
{
    stream << field_0x4 << field_0x8 << field_0xc << field_0xe;
}

void EFontCharacter::Read(EStream &stream)
{
    if (m_typeInfo.mNoName)
        return;
    stream >> field_0x4 >> field_0x8 >> field_0xc >> field_0xe;
}

void EFontCharacter::Load(EFile &file)
{
    if (m_typeInfo.mNoName)
        return;
    file >> field_0x4 >> field_0x8 >> field_0xc >> field_0xe;
}

EFontPage::EFontPage() : mShaderId(0), mShader(0)
{
}

void EFontPage::Write(EStream &stream)
{
    stream << mShaderId << field_0xc << field_0x10;
}

void EFontPage::Read(EStream &stream)
{
    DeallocateShader();
    if (m_typeInfo.mNoName)
        return;
    stream >> mShaderId >> field_0xc >> field_0x10;
}

void EFontPage::Load(EFile &file)
{
    DeallocateShader();
    if (m_typeInfo.mNoName)
        return;
    file >> mShaderId >> field_0xc >> field_0x10;
}

inline void EFontPage::DeallocateShaderInline()
{
    if (mShader) {
        mShader->DelRef();
        mShader = 0;
    }
}

void EFontPage::DeallocateShader()
{
    DeallocateShaderInline();
}

EFontSize::EFontSize() : mCharacters(237)
{
    field_0xc = 1;
    field_0x8 = 0;
    mSize = 0;
}

EFontSize::~EFontSize()
{
    Deallocate();
}

inline void EFontSize::DeallocateInline()
{
    mCharacters.SafeDeleteAll();
    DeallocatePages();
}

void EFontSize::Deallocate()
{
    DeallocateInline();
}

void EFontSize::DeallocateShaders()
{
    for (int i = 0; i < mPages.GetCount(); i++)
        mPages[i]->DeallocateShaderInline();
}

void EFontSize::DeallocatePages()
{
    mPages.SafeDeleteAll();
}

void EFontSize::Write(EStream &stream)
{
    stream << (u32)mSize << field_0x8 << field_0xc << mCharacters << mPages;
}

void EFontSize::Read(EStream &stream)
{
    DeallocateInline();
    if (m_typeInfo.mNoName)
        return;
    stream >> (u32 &)mSize >> field_0x8 >> field_0xc >> mCharacters >> mPages;
}

void EFontSize::Load(EFile &file)
{
    DeallocateInline();
    if (m_typeInfo.mNoName)
        return;
    file >> (u32 &)mSize >> field_0x8 >> field_0xc >> mCharacters >> mPages;
}

EFontData::EFontData() : field_0x28(237)
{
    field_0x10 = 0;
    field_0x14 = 0;
    field_0x1c = 0;
    field_0x18 = 0;
    field_0x20 = 0;
    field_0x24 = 0;
}

EFontData::~EFontData()
{
    Deallocate();
}

inline void EFontData::DeallocateInline()
{
    mSizes.SafeDeleteAll();
    field_0x28.RemoveAll();
}

void EFontData::Deallocate()
{
    DeallocateInline();
}

void EFontData::Write(EStream &stream)
{
    stream << mSizes << (u32)field_0x10 << (u32)field_0x14 << (u32)field_0x20 << (u32)field_0x18
           << (u32)field_0x1c << (u32)field_0x24 << field_0x28;
}

void EFontData::Read(EStream &stream)
{
    DeallocateInline();
    if (m_typeInfo.mNoName)
        return;
    stream >> mSizes >> (u32 &)field_0x10 >> (u32 &)field_0x14 >> (u32 &)field_0x20 >> (u32 &)field_0x18 >>
        (u32 &)field_0x1c >> (u32 &)field_0x24 >> field_0x28;
}

void EFontData::Load(EFile &file)
{
    DeallocateInline();
    if (m_typeInfo.mNoName)
        return;
    file >> mSizes >> (u32 &)field_0x10 >> (u32 &)field_0x14 >> (u32 &)field_0x20 >> (u32 &)field_0x18 >>
        (u32 &)field_0x1c >> (u32 &)field_0x24 >> field_0x28;
}

// The containers' stream operators (Wii names).
template <>
EStream &operator<<(EStream &stream, const THashTable<u32, EFontCharacter *> &table)
{
    stream << table.mTableSize << (u32)table.GetSize();
    for (EHashTableNode *node = table.mList.Head(); node; node = node->mNext)
        stream << node->mKey << (EStorable *)node->mValue;
    return stream;
}

template <>
EStream &operator<<(EStream &stream, const THashTable<u32, int> &table)
{
    stream << table.mTableSize << (u32)table.GetSize();
    for (EHashTableNode *node = table.mList.Head(); node; node = node->mNext)
        stream << node->mKey << node->mValue;
    return stream;
}

template <>
EStream &operator>>(EStream &stream, THashTable<u32, int> &table)
{
    table.RemoveAll();
    u32 tableSize;
    stream >> tableSize;
    table.SetTableSize(tableSize);
    int count;
    stream >> (u32 &)count;
    while (count--) {
        u32 key;
        u32 value;
        stream >> key >> value;
        table.Insert(key, value, true);
    }
    return stream;
}

template <>
EFile &operator>>(EFile &file, THashTable<u32, int> &table)
{
    table.RemoveAll();
    u32 tableSize;
    file >> tableSize;
    table.SetTableSize(tableSize);
    int count;
    file >> (u32 &)count;
    while (count--) {
        u32 key;
        u32 value;
        file >> key >> value;
        table.Insert(key, value, true);
    }
    return file;
}

template <>
EStream &operator>>(EStream &stream, THashTable<u32, EFontCharacter *> &table)
{
    table.RemoveAll();
    u32 tableSize;
    stream >> tableSize;
    table.SetTableSize(tableSize);
    int count;
    stream >> (u32 &)count;
    while (count--) {
        u32 key;
        EStorable *object;
        stream >> key >> object;
        EFontCharacter *character = (EFontCharacter *)object;
        table.Insert(key, character, true);
    }
    return stream;
}

template <>
EStream &operator>>(EStream &stream, TArray<EFontPage *, TArrayDefaultAllocator> &array)
{
    int count;
    stream.Read(&count, 4);
    array.SetSize(count, 0);
    for (int i = 0; i < count; i++) {
        EFontPage *&page = array[i];
        EStorable *object;
        stream >> object;
        page = (EFontPage *)object;
    }
    return stream;
}

template <>
EFile &operator>>(EFile &file, THashTable<u32, EFontCharacter *> &table)
{
    table.RemoveAll();
    u32 tableSize;
    file >> tableSize;
    table.SetTableSize(tableSize);
    int count;
    file >> (u32 &)count;
    while (count--) {
        u32 key;
        EStorable *object;
        file >> key >> object;
        EFontCharacter *character = (EFontCharacter *)object;
        table.Insert(key, character, true);
    }
    return file;
}

template <>
EStream &operator<<(EStream &stream, const TNodeList<EFontSize *> &list)
{
    stream << (u32)list.GetSize();
    for (ENodeListNode *node = list.mList.Head(); node; node = node->mNext)
        stream << (EStorable *)node->mData;
    return stream;
}

template <>
EStream &operator>>(EStream &stream, TNodeList<EFontSize *> &list)
{
    list.RemoveAll();
    int count;
    stream >> (u32 &)count;
    while (count--) {
        EStorable *object;
        stream >> object;
        list.AddTail((EFontSize *)object);
    }
    return stream;
}

template <>
EStream &operator<<(EStream &stream, const TArray<EFontPage *, TArrayDefaultAllocator> &array)
{
    int count = array.GetCount();
    stream << (u32)count;
    for (int i = 0; i < count; i++)
        stream << (EStorable *)array[i];
    return stream;
}

template <>
void TArray<EFontPage *, TArrayDefaultAllocator>::SafeDeleteAll()
{
    SafeDeleteAllBody();
}
