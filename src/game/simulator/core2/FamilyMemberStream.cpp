#include "game/simulator/core2/FamilyImpl.h"
#include "game/simulator/core2/ReconContainer.h"
#include "game/simulator/core2/ReconObject.h"

inline void FamilyMember::DoStream(ReconBuffer *buffer, int) { buffer->Recon32(&mGUID, 1); }

template <>
void DoContainerStream(eastl::vector<FamilyMember, eastl::allocator> &items, FamilyMember *,
                       ReconBuffer *buffer, int version)
{
    StreamContainer(items, buffer, version);
}
