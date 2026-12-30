#include "base/core/TArray.h"
#include "base/core/EFileSystem.h"
#include "base/core/ENDummy.h"
#include "common/EString.h"
#include "common/EVec3.h"
#include "common/types.h"
#include "engine/graphics/EACTrackStreams.h"
#include "engine/graphics/EShaderRenderPassDef.h"

// The game's out-of-line copies of TArray. Stand-ins for the element types: these copies use no
// more than their size.
class ERTexture;
class EFontPage;
class ESubModelShader;
class EILight;

#define TARRAY_INIT(T)                                                                         \
    template <> TArray<T, TArrayDefaultAllocator>::TArray()                                    \
    {                                                                                          \
        Init();                                                                                \
    }

#define TARRAY_DESTROY(T)                                                                      \
    template <> TArray<T, TArrayDefaultAllocator>::~TArray()                                   \
    {                                                                                          \
        Deallocate();                                                                          \
    }

#define TARRAY_FREE_ALL(T)                                                                     \
    template <> void TArray<T, TArrayDefaultAllocator>::FreeAll()                              \
    {                                                                                          \
        T *item = mData;                                                                       \
        int count = mCount;                                                                    \
        while (count--)                                                                        \
            MainHeap()->Free(*item++);                                                   \
        Deallocate();                                                                          \
    }

#define TARRAY_ADD(T)                                                                          \
    template <> void TArray<T, TArrayDefaultAllocator>::Add(T const &item)                     \
    {                                                                                          \
        Insert(&item, mCount, 1);                                                              \
    }

#define TARRAY_INSERT(T)                                                                       \
    template <> void TArray<T, TArrayDefaultAllocator>::Insert(T const *items, int position, int count)\
    {                                                                                          \
        InsertBody(items, position, count);                                                    \
    }

#define TARRAY_SET_SIZE(T)                                                                     \
    template <> void TArray<T, TArrayDefaultAllocator>::SetSize(int count, int capacity)       \
    {                                                                                          \
        SetSizeBody(count, capacity);                                                          \
    }

template <> inline EShaderRenderPassDef *
TArray<EShaderRenderPassDef, TArrayDefaultAllocator>::AllocateItems(int capacity)
{
    unsigned long size = capacity * sizeof(EShaderRenderPassDef);
    return (EShaderRenderPassDef *)MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

template <> inline ENDummyPoint *
TArray<ENDummyPoint, TArrayDefaultAllocator>::AllocateItems(int capacity)
{
    unsigned long size = capacity * sizeof(ENDummyPoint);
    return (ENDummyPoint *)MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

template <> inline ENCameraPoint *
TArray<ENCameraPoint, TArrayDefaultAllocator>::AllocateItems(int capacity)
{
    unsigned long size = capacity * sizeof(ENCameraPoint);
    return (ENCameraPoint *)MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

template <> inline EFileSystem::FileCreator *
TArray<EFileSystem::FileCreator, TArrayDefaultAllocator>::AllocateItems(int capacity)
{
    unsigned long size = capacity * sizeof(EFileSystem::FileCreator);
    return (EFileSystem::FileCreator *)MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

TARRAY_SET_SIZE(EShaderRenderPassDef)
TARRAY_SET_SIZE(u8 *)
TARRAY_SET_SIZE(int)
TARRAY_SET_SIZE(u32)
TARRAY_SET_SIZE(ERTexture *)
TARRAY_SET_SIZE(f32)
TARRAY_SET_SIZE(u8)
TARRAY_SET_SIZE(EVec3)
TARRAY_SET_SIZE(ENDummyPoint)
TARRAY_SET_SIZE(ENCameraPoint)
TARRAY_SET_SIZE(EFontPage *)
TARRAY_SET_SIZE(EACTrackMorphWeightChannelStreams)
TARRAY_SET_SIZE(ESubModelShader *)
TARRAY_SET_SIZE(EILight *)
TARRAY_SET_SIZE(EFileSystem::FileCreator)
TARRAY_SET_SIZE(EString)
TARRAY_INSERT(u8 *)
TARRAY_INSERT(int)
TARRAY_INSERT(u32)
TARRAY_INSERT(ESubModelShader *)
TARRAY_INSERT(EVec3)
TARRAY_INSERT(EILight *)
TARRAY_INSERT(EFileSystem::FileCreator)
TARRAY_INSERT(EString)
TARRAY_ADD(u8 *)
TARRAY_ADD(int)
TARRAY_ADD(EFileSystem::FileCreator)
TARRAY_ADD(u32)
TARRAY_ADD(ESubModelShader *)
TARRAY_ADD(EVec3)

template <> int TArray<u32, TArrayDefaultAllocator>::Search(const u32 &item) const
{
    return SearchBody(item);
}
TARRAY_ADD(EILight *)
TARRAY_ADD(EString)
TARRAY_FREE_ALL(u8 *)
template <> void TArray<EFileSystem::FileCreator, TArrayDefaultAllocator>::Deallocate()
{
    DeallocateBody();
}
TARRAY_INIT(u8 *)
TARRAY_INIT(int)
TARRAY_INIT(EFileSystem::FileCreator)
TARRAY_INIT(ENDummyPoint)
TARRAY_INIT(ENCameraPoint)
TARRAY_INIT(EVec3)
TARRAY_INIT(u32)
TARRAY_INIT(ERTexture *)
TARRAY_INIT(float)
TARRAY_INIT(u8)
TARRAY_INIT(EFontPage *)
TARRAY_INIT(EACTrackMorphWeightChannelStreams)
template <> void TArray<EACTrackMorphWeightChannelStreams, TArrayDefaultAllocator>::Deallocate()
{
    DeallocateBody();
}
TARRAY_INIT(ESubModelShader *)
TARRAY_INIT(EILight *)
TARRAY_INIT(EShaderRenderPassDef)
TARRAY_DESTROY(u8 *)
TARRAY_DESTROY(int)
TARRAY_DESTROY(EFileSystem::FileCreator)
TARRAY_DESTROY(ENDummyPoint)
TARRAY_DESTROY(ENCameraPoint)
TARRAY_DESTROY(EVec3)
TARRAY_DESTROY(u32)
TARRAY_DESTROY(ERTexture *)
TARRAY_DESTROY(float)
TARRAY_DESTROY(u8)
TARRAY_DESTROY(EFontPage *)
template <> TArray<EACTrackMorphWeightChannelStreams, TArrayDefaultAllocator>::~TArray()
{
    DeallocateBody();
}
TARRAY_DESTROY(ESubModelShader *)
TARRAY_DESTROY(EShaderRenderPassDef)
TARRAY_DESTROY(EILight *)

template <> TArray<EShaderRenderPassDef, TArrayDefaultAllocator> &
TArray<EShaderRenderPassDef, TArrayDefaultAllocator>::operator=(
    const TArray<EShaderRenderPassDef, TArrayDefaultAllocator> &other)
{
    return AssignBody(other);
}
