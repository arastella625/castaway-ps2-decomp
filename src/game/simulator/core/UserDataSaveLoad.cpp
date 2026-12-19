#include "game/simulator/core/UserDataSaveLoad.h"

#include "common/EGlobal.h"
#include "common/ReconBuffer.h"
#include "game/cas/CasSimDescription.h"

// Wii: DoStream__16UserDataSaveLoadFP11ReconBufferi. A description is read only when the
// stream holds one, marked by -275 (0xfeed), the magic CasSimDescription::DoStream writes.
void UserDataSaveLoad::DoStream(ReconBuffer *buffer, int version)
{
    buffer->Recon32(&mRelationshipId, 1);
    if (buffer->IsReading()) {
        if (CasSimDescription::StreamReadUniqueIdentifier(buffer, version) == -275)
            mSimDescription->DoStream(buffer, version, false);
    } else if (buffer->IsWriting() || buffer->IsCounting()) {
        mSimDescription->DoStream(buffer, version, true);
    } else {
        return;
    }
    if (buffer->IsReading()) {
        const RelationshipTable *row = _globals.GetRelationshipTableRow(mRelationshipId);
        if (row) {
            ewcsncpy(mSimDescription->firstName, row->mFirstName, 32);
            ewcsncpy(mSimDescription->lastName, row->mLastName, 32);
        }
    }
}
