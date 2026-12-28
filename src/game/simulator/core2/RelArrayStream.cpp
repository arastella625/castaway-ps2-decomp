#include "game/simulator/core2/RelMatrixImpl.h"

#include "game/simulator/core2/ReconContainer.h"

template <>
void DoContainerStream(RelArray &items, RelInt *, ReconBuffer *buffer, int version)
{
    StreamContainer(items.mValues, buffer, version);
}
