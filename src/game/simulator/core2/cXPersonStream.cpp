#include "base/core/engine/dependencies/EAHeap.h"
#include "common/ReconBuffer.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/targets/tsc5/ActionMenu.h"

// Saves before version 98 have 0x50 values of person data in the old order; those before 114 are one
// value short.
void cXPerson::ReconStream(ReconBuffer *buffer, int version, bool full)
{
    cXObject::ReconStream(buffer, version, full);
    mAnimator->ReconStream(buffer, version);
    buffer->ReconFloat(mMotives.mMotives, 16);
    buffer->ReconFloat(mMotives.mOldMotives, 16);
    if (version < 0x62) {
        s16 *data = (s16 *)MainHeap()->MallocWrapper(0x50 * sizeof(s16), 0);
        if (buffer->IsWriting())
            UpdatetoNewPersonData(data, false);
        buffer->Recon16(data, 0x50);
        if (buffer->IsReading())
            UpdatetoNewPersonData(data, true);
        MainHeap()->Free(data);
    } else if (version < 0x72) {
        buffer->Recon16(mPersonData, 0x23);
        SetPersonData(0x23, 0);
    } else {
        buffer->Recon16(mPersonData, 0x24);
    }
    DoContainerStream(mRoutes, mRoutes.begin(), buffer, version);
    int count = mActionQueue.Count();
    buffer->ReconInt(&count, 1);
    for (int i = 0; i < count; i++) {
        if (buffer->IsReading()) {
            ActionMenu::MenuInteraction empty;
            mActionQueue.Insert((const Interaction &)empty, mActionQueue.Count());
        }
        mActionQueue.At(i)->DoStream(buffer, version);
    }
    DoContainerStream(mObjectRecords, mObjectRecords.begin(), buffer, version);
    DoContainerStream(mMotiveIncs, mMotiveIncs.begin(), buffer, version);
    buffer->ReconBool((bool *)&field_0x538);
}
