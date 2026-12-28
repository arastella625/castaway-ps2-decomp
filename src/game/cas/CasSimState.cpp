#include "game/cas/CasEvent.h"

// Inlined here, as in the event classes beside CasEvent's destructor. It comes before the
// events' headers, whose own inline destructors call it.
inline CasEvent::~CasEvent()
{
}

#include "game/cas/CasSimState.h"

#include "game/cas/CasEvents.h"
#include "game/cas/CasMediatorInline.h"
#include "common/EGlobal.h"
#include "game/cas/CasUtils.h"
#include "game/cas/SimBodyPart.h"
#include "game/simulator/core/ClothingItem.h"
#include "game/ui/targets/cas/CasEventResetCharacter.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/LatticeParam.h"

inline CasEventResetCharacterDraw::~CasEventResetCharacterDraw() {}

inline CasListener::~CasListener()
{
}

CasSimState::CasSimState() : mSimDescription(0), mStoredDescription(0), mId(0)
{
    mSimDescription = new CasSimDescription(false);
    mStoredDescription = new CasSimDescription(false);
}

CasSimState::CasSimState(const CasSimDescription &description, int id)
    : mSimDescription(0), mStoredDescription(0), mId(id)
{
    mSimDescription = new CasSimDescription(description);
    mStoredDescription = new CasSimDescription(description);
}

CasSimState::~CasSimState()
{
    if (mSimDescription) {
        delete mSimDescription;
        mSimDescription = 0;
    }
    if (mStoredDescription) {
        delete mStoredDescription;
        mStoredDescription = 0;
    }
}

// Steps the description, then tells everyone what it became.
void CasSimState::HandleEventChangeCharacter(const CasEventChangeCharacter &event)
{
    u8 a = 0;
    u8 b = 0;
    mSimDescription->HandleEventChangeCharacter(event, a, b);
    if (event.GetChangeType() == 0 || event.GetChangeType() == 1) {
        mMediator->PostEventInline(CasEventChangeCharacter(
            event.GetPart(), CasEventChangeCharacter::CHANGE_TYPE_DONE, b, a, 0));
    }
}

// Goes back to the stored Sim, as the species the event names: the names stay, the look is
// cleared. Clothes that aren't the stored Sim's own go back to nobody.
void CasSimState::HandleEventResetCharacter(const CasEventResetCharacter &event)
{
    if (!mSimDescription || !mStoredDescription)
        return;
    Character::eSpecies oldSpecies = mSimDescription->GetSpecies();
    Character::eSpecies species = event.GetSpecies();
    if (oldSpecies != species) {
        bool male = true;
        switch (species) {
        case 0:
            male = true;
            break;
        case 1:
            male = false;
            break;
        }
        u16 firstName[32];
        u16 lastName[32];
        ewcsncpy(firstName, mStoredDescription->firstName, 32);
        ewcsncpy(lastName, mStoredDescription->lastName, 32);
        mStoredDescription->ClearSim(male, false, true);
        ewcsncpy(mStoredDescription->firstName, firstName, 32);
        ewcsncpy(mStoredDescription->lastName, lastName, 32);
    }
    if (!CasUtils::UseArchetypeInline()) {
        s16 neighborID = UIDB::UIDBGetInt("CAS_neighborID");
        for (u8 part = Character::BODY_PART_FIRST; part <= 0x28; part++) {
            SimBodyPart *edited = mSimDescription->GetBodyPart((Character::eBodyPart)part);
            SimBodyPart *stored = mStoredDescription->GetBodyPart((Character::eBodyPart)part);
            if (edited && stored) {
                ClothingItem *editedItem = edited->GetClothingItem();
                ClothingItem *storedItem = stored->GetClothingItem();
                if (editedItem != storedItem || (storedItem && storedItem->field_0xc == 0)) {
                    if (editedItem)
                        editedItem->SetNeighborID(0);
                    if (storedItem)
                        storedItem->SetNeighborID(neighborID);
                }
            }
        }
    }
    mSimDescription->CopyFrom(*mStoredDescription);
    mMediator->PostEventInline(CasEventResetCharacterDraw(oldSpecies != species, true, 0, false));
}

void CasSimState::HandleEventInitCharacter(const CasEventInitCharacter &event)
{
    CasSimDescription *description = event.GetSimDescription();
    if (mId == event.getId()) {
        mStoredDescription->CopyFrom(*description);
        mSimDescription->CopyFrom(*description);
    }
}

void CasSimState::HandleEventStoreCharacter(const CasEventStoreCharacter &event)
{
    mStoredDescription->CopyFrom(*mSimDescription);
}

// The body's regions go to the lattice values, the face's to the morph targets.
void CasSimState::HandleEventMorphCharacter(const CasEventMorphCharacter &event)
{
    if (mSimDescription) {
        switch (event.GetMorphRegion()) {
        case 0:
            mSimDescription->LatticeMorphValue((Sim::eLatticeMorphRegion)1) = event.GetMorphValue();
            break;
        case 1:
            mSimDescription->LatticeMorphValue((Sim::eLatticeMorphRegion)2) = event.GetMorphValue();
            break;
        case 2:
            mSimDescription->LatticeMorphValue((Sim::eLatticeMorphRegion)0) = event.GetMorphValue();
            break;
        case 3:
            mSimDescription->LatticeMorphValue((Sim::eLatticeMorphRegion)3) = event.GetMorphValue();
            break;
        case 4:
        case 5:
        case 6:
        case 7: {
            Sim::eMorphTargetRegion region =
                MorphTargetParam::Instance()->ConvertEventRegionToMorphTargetParamRegion(
                    event.GetMorphRegion());
            mSimDescription->SetMorphTargetValue(region, event.GetMorphValue());
            break;
        }
        }
    }
}

CasSimDescription *CasSimState::GetSimDescription()
{
    return mSimDescription;
}
