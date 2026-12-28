#include "game/simulator/core/IFFResFile2.h"
#include "game/simulator/core2/ReconContainer.h"
#include "game/simulator/core2/ReconObject.h"

inline void IFFResList::DoStream(ReconBuffer *buffer, int version)
{
    int type = mType;
    buffer->Recon32(&type, 1);
    mType = type;
    DoContainerStream(mNodes, mNodes.begin(), buffer, version);
}

template <>
void DoContainerStream(eastl::vector<IFFResList, eastl::allocator> &items, IFFResList *,
                       ReconBuffer *buffer, int version)
{
    StreamContainer(items, buffer, version);
}
