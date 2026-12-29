#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/GameData.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/cXObject.h"

// Sends the family to another lot. Only the Sims whose IDs are in this object's temps go: they
// remember the lot they come from (person data 0x2B), and everyone else gets 0 there.
void cXObject::TransitionToLot(s16 lot, s16 type, s16 transition)
{
    if (type != 5)
        return;
    Neighborhood *neighborhood = GetNeighborhood();
    for (s16 id = neighborhood->GetNextNeighborIDInline(0); id; id = neighborhood->GetNextNeighborIDInline(id))
        neighborhood->FindNeighborByIDInline(id)->mPersonData[0x2b] = 0;
    s16 *temps = mTemps;
    for (int i = 0; i < 6; i++) {
        if (temps && temps[i] > 0) {
            Neighbor *neighbor = neighborhood->FindNeighborByIDInline(temps[i]);
            if (neighbor) {
                s16 from = _globals.mHouse->mLot;
                neighbor->mPersonData[0x2b] = from;
            }
        }
    }
    Globs::pEORGlobals->field_0x48c = 1;
    Globs::pEORGlobals->mTransitionLot = lot;
    Globs::pEORGlobals->field_0x47c = 1;
    Globs::pEORGlobals->mTransitionID = transition;
    Family *family = GetNeighborhood()->GetFamilyInline(_gd.GetSelectedFamily());
    if (family)
        family->SetHouseNumber(Globs::pEORGlobals->mTransitionLot);
}
