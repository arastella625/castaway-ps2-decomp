#include "base/core/EBitArrayInline.h"
#include "engine/resource/ERAnim.h"
#include "engine/resource/ERSoundEvent.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERAnim::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERAnim::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERAnim::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERAnim::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERAnim::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *ERAnim::operator new(unsigned int size)
{
    return _animman.Alloc(size, 8);
}

void *ERAnim::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERAnim::New()
{
    return new ERAnim;
}

void ERAnim::Construct(ERAnim *object)
{
    new (object) ERAnim;
}

void ERAnim::Destruct(ERAnim *object)
{
    object->ERAnim::~ERAnim();
}

void ERAnim::Refresh(EFile *file)
{
    if (file) {
        Load(file);
    }
}

inline EAnimSettings::EAnimSettings()
{
    field_0x0 = 60.0f;
    field_0x8 = 0xFB;
    field_0x10 = 3;
    field_0x12 = 1;
    field_0x4 = 1.0f;
    field_0x20 = 0.08f;
    field_0x11 = 0;
    field_0x24 = 0.01f;
    field_0x14 = 0;
    field_0x1c = 0.5f;
    field_0x18 = 0;
    field_0xc = 0xE;
}

ERAnim::ERAnim()
{
    field_0x18 = 0;
    field_0x1c = field_0x28 = EVec3(1.0f);
    m_allocatedAnims++;
}

// Wii: exceptionTable, the animations whose sounds are let go with them. Three of the four are 0.
extern const u32 exceptionTable[4];

static inline bool IsException(u32 id)
{
    for (u32 i = 0; i < 4; i++) {
        if (id == exceptionTable[i])
            return true;
    }
    return false;
}

ERAnim::~ERAnim()
{
    m_allocatedAnims--;
    if (IsException(field_0x8)) {
        int count = mNotes.GetCount();
        for (int i = 0; i < count; i++) {
            if (mNotes[i].mType == 5) {
                u32 id = EResourceManager::CalcId(mNotes[i].mName.data, true);
                ERSoundEvent *event = (ERSoundEvent *)g_soundeventman.AddRef(id, 0, 0);
                if (event) {
                    event->DelRefSoundsEffectsAsync();
                    g_soundeventman.DelRef(id, 1);
                }
            }
        }
    }
}

void *ERAnimBitArray::AllocateMemory(unsigned long size)
{
    return _animman.Alloc(size, 8);
}

void ERAnimBitArray::FreeMemory(void *memory)
{
    if (memory)
        _animman.Free(memory);
}
