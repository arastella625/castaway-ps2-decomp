#include "game/simulator/core/IFFResFile2.h"
#include "game/simulator/core2/ReconContainer.h"
#include "game/simulator/core2/ReconObject.h"

// The file keeps the ID in two bytes.
inline void IFFResNode::DoStream(ReconBuffer *buffer, int)
{
    buffer->Recon32(&mOffset, 1);
    s16 id = mID;
    buffer->Recon16(&id, 1);
    mID = id;
    buffer->Recon16(&mFileFlags, 1);
    if (buffer->IsReading())
        mFlags = mFileFlags;
    buffer->ReconString(mName);
}

template <>
void DoContainerStream(eastl::vector<IFFResNode, eastl::allocator> &items, IFFResNode *,
                       ReconBuffer *buffer, int version)
{
    StreamContainer(items, buffer, version);
}
