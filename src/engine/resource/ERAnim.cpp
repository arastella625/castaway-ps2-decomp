#include "base/core/EBitArrayInline.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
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

// How a file has each part of an animation; the names are ours.
void ReadNotes(TArray<EAnimNote, TArrayERAnimAllocator> &notes, EFile *file)
{
    int count;
    file->Read(&count, 4);
    notes.SetSize(count, 0);
    for (int i = 0; i < count; i++) {
        file->Read(&notes[i].field_0x0, 4);
        file->Read(&notes[i].mType, 4);
        char name[0x200];
        char *next = name;
        do {
            file->Read(next, 1);
        } while (*next++);
        notes[i].mName = name;
    }
}

void ReadNodes(TArray<EAnimNodeDataPos, TArrayERAnimAllocator> &nodes, EFile *file)
{
    int count;
    file->Read(&count, 4);
    nodes.SetSize(count, 0);
    for (int i = 0; i < count; i++) {
        file->Read(&nodes[i].mRotation, 4);
        file->Read(&nodes[i].field_0x8, 4);
        file->Read(&nodes[i].field_0xc, 4);
        file->Read(&nodes[i].mVisible, 4);
        file->Read(&nodes[i].field_0x14, 4);
        file->Read(&nodes[i].field_0x18, 4);
        file->Read(&nodes[i].field_0x1c, 4);
        file->Read(&nodes[i].field_0x20, 4);
    }
}

void ReadEvents(TArray<EAnimEvent, TArrayERAnimAllocator> &events, EFile *file)
{
    int count;
    file->Read(&count, 4);
    events.SetSize(count, 0);
    for (int i = 0; i < count; i++) {
        file->Read(&events[i].field_0x0, 0x40);
        file->Read(&events[i].field_0x40, 4);
        file->Read(&events[i].mFrame, 4);
        file->Read(&events[i].field_0x48, 4);
        file->Read(&events[i].field_0x4c, 4);
    }
}

static inline void ReadMorphChannels(TArray<EMorphWeightChannelNodeDataPos, TArrayERAnimAllocator> &channels, EFile *file)
{
    int count;
    file->Read(&count, 4);
    channels.SetSize(count, 0);
    for (int i = 0; i < count; i++)
        file->Read(&channels[i].mWeight, 4);
}

static inline void ReadFloats(TArray<f32, TArrayERAnimAllocator> &values, EFile *file)
{
    int count;
    file->Read(&count, 4);
    values.SetSize(count, 0);
    for (int i = 0; i < count; i++)
        file->Read(&values[i], 4);
}

static inline void ReadBits(ERAnimBitArray &bits, EFile *file)
{
    int count;
    file->Read(&count, 4);
    bits.SetSize(0, 0);
    bits.SetSize(count, 0);
    u32 size = bits.GetElementCount() * 4;
    file->Read(bits.mData, size);
}

static inline void ReadSettings(EAnimSettings &settings, EFile *file)
{
    file->Read(&settings.field_0x0, 4);
    file->Read(&settings.field_0x4, 4);
    file->Read(&settings.field_0x8, 4);
    file->Read(&settings.mBlendType, 1);
    file->Read(&settings.field_0x14, 4);
    file->Read(&settings.field_0x18, 4);
    file->Read(&settings.field_0x1c, 4);
    file->Read(&settings.mBlendTime, 4);
    file->Read(&settings.field_0x10, 1);
    file->Read(&settings.field_0x11, 1);
}

void ERAnim::LoadFromFile(EFile *file, u32 version)
{
    file->Read(&field_0x18, 4);
    file->Read(&field_0x1c, 12);
    file->Read(&field_0x28, 12);
    ReadNodes(mNodes, file);
    if (version >= 20)
        ReadMorphChannels(mMorphChannels, file);
    file->Read(&field_0x4c, 4);
    ReadFloats(field_0x50, file);
    ReadBits(mBits, file);
    ReadSettings(mSettings, file);
    ReadNotes(mNotes, file);
    ReadEvents(mEvents, file);
    field_0x14 = (int)((f32)field_0x18 / mSettings.field_0x0 * 1000.0f);
    int count = mNotes.GetCount();
    if (count) {
        // Long enough for the last note.
        int last = mNotes[count - 1].field_0x0;
        if ((int)field_0x14 < last)
            field_0x14 = last;
    }
}

// Version 21 has no notes.
void ERAnim::OldLoadFromFile(EFile *file, u32 version)
{
    file->Read(&field_0x18, 4);
    file->Read(&field_0x1c, 12);
    file->Read(&field_0x28, 12);
    ReadNodes(mNodes, file);
    if (version >= 20)
        ReadMorphChannels(mMorphChannels, file);
    file->Read(&field_0x4c, 4);
    ReadFloats(field_0x50, file);
    ReadBits(mBits, file);
    ReadSettings(mSettings, file);
    ReadEvents(mEvents, file);
    field_0x14 = (int)((f32)field_0x18 / mSettings.field_0x0 * 1000.0f);
}

#ifdef NON_MATCHING
// Version 21 alone; the Wii has the rest of it inline here. 9 of 44 words differ, all from one nop
// the game has after the first return: the unused locals give its frame. ERModel::LoadModel is
// parked for the same two signs, locals that are never used and a nop.
void ERAnim::OldLoad(EFile *file)
{
    EDataHeader header;
    if (header.Read(*file, 'ANIM', 0x15, 0x15)) {
        u32 unused[4];
        header.GetName();
        field_0x10_a = header.field_0x10;
        OldLoadFromFile(file, header.field_0x4);
        return;
    }
}
#endif

void ERAnim::Load(EFile *file)
{
    EDataHeader header;
    if (header.Read(*file, 'ANIM', 0x12, 0x16)) {
        header.GetName();
        field_0x10_a = header.field_0x10;
        LoadFromFile(file, header.field_0x4);
    } else {
        file->Seek(0, EFile::SeekType_Unnamed);
        OldLoad(file);
    }
    if (IsException(field_0x8)) {
        int count = mNotes.GetCount();
        for (int i = 0; i < count; i++) {
            if (mNotes[i].mType == 5) {
                u32 id = EResourceManager::CalcId(mNotes[i].mName.data, true);
                ERSoundEvent *event = (ERSoundEvent *)g_soundeventman.AddRef(id, 0, 0);
                if (event) {
                    event->AddRefSoundsEffects();
                    g_soundeventman.DelRef(id, 1);
                }
            }
        }
    }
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
