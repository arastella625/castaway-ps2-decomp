#include "engine/resource/ResourceTArray.h"
#include "base/core/EFile.h"
#include "base/core/ENDummy.h"
#include "base/core/SimsLightInfo.h"
#include "engine/graphics/EAnimNodeData.h"
#include "engine/graphics/ESubModel.h"
#include "engine/resource/ERAnim.h"
#include "engine/resource/ERCharacter.h"

// The out-of-line copies of TArray that the resource unity has, for the arrays inside
// resources. The bodies are base/core/TArray.h's; only the allocator differs.

// Wii names; stand-ins. These copies use no more than the size, and where the vptr sits.
class ENLattice {
public:
    u8 pad_0x0[0xac];
    // vptr 0xAC
    virtual ~ENLattice();
};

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

// The inner array's destructor is inlined into the outer's.
template <> inline SndEvtHit::~TArray()
{
    Deallocate();
}

TARRAY_SET_SIZE(SimsLightInfo, TArrayERModelAllocator)
TARRAY_SET_SIZE(SndEvtHitPatch, TArrayERSoundEventAllocator)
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
