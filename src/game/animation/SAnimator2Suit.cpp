#include "game/animation/SAnimator2.h"

#include "game/simulator/core2/cXPerson.h"

// Gives the Sim the model for person data 2, its outfit, once the model it has is loaded: 0 its
// own clothes, 3 its work clothes, the others a costume. A service NPC or a Sim without a
// description keeps what it has.
void SAnimator2::updateRenderModels()
{
    if (mPerson->GetServiceNPC() || !mPerson->GetSimDescription())
        return;
    s16 outfit = mPerson->GetPersonData(2);
    if (mOutfit == outfit)
        return;
    if (mESim && mESim->mPendingAnim != -1)
        return;
    if (mESim && mESim->HasQueuedOperation())
        return;
    int changed;
    switch (outfit) {
    case 0:
        changed = wearNormal();
        break;
    case 3:
        changed = setJobModel();
        break;
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        changed = setNewModel(GetCostumeName((OutfitS2C)outfit), false, true);
        break;
    default:
        changed = wearNormal();
        break;
    }
    if (changed)
        mOutfit = outfit;
}
