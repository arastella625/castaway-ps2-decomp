#include "common/EASTLVector.h"
#include "common/ReconBuffer.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/ReconContainer.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/cXPerson.h"

// What a Sim's save streams from its vectors of routes, records and motive changes. The Wii has a
// DoStream for each type; PS2 inlines them.
inline void ObjectRecord::DoStream(ReconBuffer *buffer, int)
{
    GetObjectModule()->DoReconObject(buffer, &mObject);
    buffer->ReconInt(&mStackSize, 1);
    buffer->ReconBool((bool *)&mSetIcon);
}

inline void MotiveInc::DoStream(ReconBuffer *buffer, int)
{
    buffer->ReconInt(&mMotive, 1);
    buffer->ReconFloat(&mDelta, 1);
    buffer->ReconFloat(&mLimit, 1);
}

VECTOR_INSERT_N(ObjectRecord, InlineAllocate, ElementCopy)
VECTOR_INSERT_N(MotiveInc, InlineAllocate, ElementCopy)
VECTOR_INSERT_N(XRoute, InlineAllocate, ElementCopy)

template <>
void DoContainerStream(eastl::vector<ObjectRecord, eastl::allocator> &items, ObjectRecord *,
                       ReconBuffer *buffer, int version)
{
    StreamContainer(items, buffer, version);
}

template <>
void DoContainerStream(eastl::vector<MotiveInc, eastl::allocator> &items, MotiveInc *,
                       ReconBuffer *buffer, int version)
{
    StreamContainer(items, buffer, version);
}

template <>
void DoContainerStream(eastl::vector<XRoute, eastl::allocator> &items, XRoute *,
                       ReconBuffer *buffer, int version)
{
    StreamContainer(items, buffer, version);
}
