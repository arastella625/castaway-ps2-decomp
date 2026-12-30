#include "engine/resource/ResourceTArray.h"
#include "base/core/EFile.h"
#include "base/core/ENDummy.h"
#include "base/core/ENLattice.h"
#include "base/core/SimsLightInfo.h"
#include "engine/graphics/EAnimNodeData.h"
#include "engine/graphics/ESubModel.h"
#include "engine/resource/ERAnim.h"
#include "engine/resource/ERCharacter.h"

// The out-of-line copies of TArray that the resource unity has, for the arrays inside
// resources. The bodies are base/core/TArray.h's; only the allocator differs.

#define TARRAY_INIT(T, A)                                                                      \
    template <> TArray<T, A>::TArray()                                                         \
    {                                                                                          \
        Init();                                                                                \
    }

#define TARRAY_DESTROY(T, A)                                                                   \
    template <> TArray<T, A>::~TArray()                                                        \
    {                                                                                          \
        Deallocate();                                                                          \
    }

#define TARRAY_SET_SIZE(T, A)                                                                  \
    template <> void TArray<T, A>::SetSize(int count, int capacity)                            \
    {                                                                                          \
        SetSizeBody(count, capacity);                                                          \
    }

template <> inline SndEvtHit::TArray()
{
    Init();
}

// The inner array's destructor is inlined into the outer's.
template <> inline SndEvtHit::~TArray()
{
    Deallocate();
}

TARRAY_SET_SIZE(SndEvtHitPatch, TArrayERSoundEventAllocator)

// An array inside an element is copied inside the outer array's loop.
template <> inline TArray<ENDummyPoint, TArrayDefaultAllocator> &TArray<ENDummyPoint, TArrayDefaultAllocator>::operator=(const TArray &other)
{
    return AssignBody(other);
}
template <> inline TArray<ENCameraPoint, TArrayDefaultAllocator> &TArray<ENCameraPoint, TArrayDefaultAllocator>::operator=(const TArray &other)
{
    return AssignBody(other);
}
template <> inline TArray<SndEvtHitPatch, TArrayERSoundEventAllocator> &TArray<SndEvtHitPatch, TArrayERSoundEventAllocator>::operator=(const TArray &other)
{
    return AssignBody(other);
}
template <> inline TArray<int, TArrayERCharacterAllocator> &TArray<int, TArrayERCharacterAllocator>::operator=(const TArray &other)
{
    return AssignBody(other);
}

TARRAY_SET_SIZE(SimsLightInfo, TArrayERModelAllocator)
TARRAY_SET_SIZE(BSplineVolume, TArrayERModelAllocator)
TARRAY_SET_SIZE(ENDummy, TArrayERModelAllocator)
TARRAY_SET_SIZE(ENCamera, TArrayERModelAllocator)
TARRAY_INIT(EAnimNodeDataPos, TArrayERAnimAllocator)
TARRAY_DESTROY(EAnimNodeDataPos, TArrayERAnimAllocator)
TARRAY_INIT(EMorphWeightChannelNodeDataPos, TArrayERAnimAllocator)
TARRAY_DESTROY(EMorphWeightChannelNodeDataPos, TArrayERAnimAllocator)
TARRAY_INIT(float, TArrayERAnimAllocator)
TARRAY_DESTROY(float, TArrayERAnimAllocator)
TARRAY_INIT(EAnimEvent, TArrayERAnimAllocator)
TARRAY_DESTROY(EAnimEvent, TArrayERAnimAllocator)
TARRAY_INIT(ESubModel, TArrayERModelAllocator)
TARRAY_DESTROY(ESubModel, TArrayERModelAllocator)
TARRAY_INIT(SimsLightInfo, TArrayERModelAllocator)
TARRAY_DESTROY(SimsLightInfo, TArrayERModelAllocator)
TARRAY_INIT(BSplineVolume, TArrayERModelAllocator)
TARRAY_DESTROY(BSplineVolume, TArrayERModelAllocator)

template <> void TArray<BSplineVolume, TArrayERModelAllocator>::FreeAll()
{
    Deallocate();
}

// The graphics unit has these out of line (0x40C738, 0x40C750); this one inlines them.
inline EAnimNodeDataPos::EAnimNodeDataPos()
{
    field_0x20 = 0;
}
inline EMorphWeightChannelNodeDataPos::EMorphWeightChannelNodeDataPos()
{
    mWeight = 0;
}

// These take a block aligned to 8, not the allocator's 16.
template <> inline EMorphWeightChannelNodeDataPos *
TArray<EMorphWeightChannelNodeDataPos, TArrayERAnimAllocator>::AllocateItems(int capacity)
{
    unsigned long size = capacity * sizeof(EMorphWeightChannelNodeDataPos);
    return (EMorphWeightChannelNodeDataPos *)_animman.Alloc(size, 8);
}

template <> inline float *
TArray<float, TArrayERAnimAllocator>::AllocateItems(int capacity)
{
    unsigned long size = capacity * sizeof(float);
    return (float *)_animman.Alloc(size, 8);
}

template <> inline EAnimNote *
TArray<EAnimNote, TArrayERAnimAllocator>::AllocateItems(int capacity)
{
    unsigned long size = capacity * sizeof(EAnimNote);
    return (EAnimNote *)_animman.Alloc(size, 8);
}

TARRAY_SET_SIZE(EAnimNodeDataPos, TArrayERAnimAllocator)
TARRAY_SET_SIZE(EMorphWeightChannelNodeDataPos, TArrayERAnimAllocator)
TARRAY_SET_SIZE(float, TArrayERAnimAllocator)
TARRAY_SET_SIZE(EAnimNote, TArrayERAnimAllocator)
TARRAY_SET_SIZE(EAnimEvent, TArrayERAnimAllocator)

TARRAY_INIT(ENLattice, TArrayERModelAllocator)
TARRAY_DESTROY(ENLattice, TArrayERModelAllocator)
TARRAY_INIT(ENDummy, TArrayERModelAllocator)
TARRAY_DESTROY(ENDummy, TArrayERModelAllocator)
TARRAY_INIT(ENCamera, TArrayERModelAllocator)
TARRAY_DESTROY(ENCamera, TArrayERModelAllocator)

// Wii: CopyTArray, an array read from a model file: the count, then each element.
#define COPY_TARRAY(T)                                                                         \
    void CopyTArray(TArray<T, TArrayERModelAllocator> &array, EFile *file)                     \
    {                                                                                          \
        int count;                                                                             \
        file->Read(&count, 4);                                                                 \
        array.SetSize(0, 0);                                                                   \
        array.SetSize(count, 0);                                                               \
        for (int i = 0; i < count; i++)                                                        \
            array[i].Read(file);                                                               \
    }

COPY_TARRAY(BSplineVolume)
COPY_TARRAY(ENCamera)
COPY_TARRAY(ENDummy)
COPY_TARRAY(SimsLightInfo)
TARRAY_INIT(SndEvtHit, TArrayERSoundEventAllocator)
TARRAY_DESTROY(SndEvtHit, TArrayERSoundEventAllocator)
TARRAY_SET_SIZE(SndEvtHit, TArrayERSoundEventAllocator)
TARRAY_INIT(ECharacterNode, TArrayERCharacterAllocator)

// A node's own array is freed inside the outer array's loops.
template <> inline TArray<int, TArrayERCharacterAllocator>::TArray()
{
    Init();
}
template <> inline TArray<int, TArrayERCharacterAllocator>::~TArray()
{
    Deallocate();
}

TARRAY_DESTROY(ECharacterNode, TArrayERCharacterAllocator)

// Member by member; written out so that TArray's copies inline it.
inline ECharacterNode &ECharacterNode::operator=(const ECharacterNode &other)
{
    field_0x0 = other.field_0x0;
    mChildren = other.mChildren;
    field_0x10 = other.field_0x10;
    field_0x1c = other.field_0x1c;
    field_0x30 = other.field_0x30;
    field_0x70 = other.field_0x70;
    field_0xb0 = other.field_0xb0;
    mName = other.mName;
    return *this;
}

TARRAY_SET_SIZE(ECharacterNode, TArrayERCharacterAllocator)
