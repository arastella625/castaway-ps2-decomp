#include "common/ReconBufferInline.h"
#include "game/simulator/core2/BehaviorFinder.h"
#include "game/simulator/core2/StackElem.h"

// The tree before the node; from version 26 the stack object comes first. The values follow the
// counts, so reading needs room behind the frame (TreeStack::ReconStream makes it).
void StackElem::ReconStream(ReconBuffer *buffer, int version, ObjectFolder *finder)
{
    if (version >= 26)
        buffer->Recon16(&mStackObject, 1);
    s16 treeID = GetTreeID();
    buffer->Recon16(&treeID, 1);
    SetTreeID(treeID);
    buffer->Recon16(&mNodeIndex, 1);
    buffer->Recon8Inline((s8 *)&mNumLocals, 1);
    buffer->Recon8Inline((s8 *)&mNumParams, 1);
    buffer->Recon16(GetParams(), mNumParams);
    buffer->Recon16(GetLocals(), mNumLocals);
    buffer->Recon32((int *)&mWaiting, 1);
    ((BehaviorFinder *)finder)->ReconBehavior(&mBehavior, buffer, version);
}
