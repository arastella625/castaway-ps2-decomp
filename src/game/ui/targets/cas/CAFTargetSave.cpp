// The map's iterators are built and copied by calls here, as the game does.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "game/ui/targets/cas/CAFTarget.h"

#include "game/GameData.h"
#include "game/cas/CasMediator.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/CasSimState.h"
#include "game/simulator/core/NeighborhoodCustomChar.h"

// Copies the slot's Sim to the family's: looks, personality, archetype and a 32 by 32 picture.
void CAFTarget::SaveCharToFamilySlot(int slot)
{
    _gd.mCustomChars[slot].SetSimInSlot(true);
    ENeighborhoodCustomChar *character = &_gd.mCustomChars[slot];
    CasSimDescription *description = mSimStates[slot]->GetSimDescription();
    CasSimDescription *copy = new CasSimDescription(true);
    copy->CopyFrom(*description);
    character->SetCustomSimDescription(copy);
    character->SetNeighborData(0, 0);
    character->SetNeighborData(5, description->GetPersonalityValue((PersonalityEnum)0) * 100);
    character->SetNeighborData(1, description->GetPersonalityValue((PersonalityEnum)1) * 100);
    character->SetNeighborData(4, description->GetPersonalityValue((PersonalityEnum)2) * 100);
    character->SetNeighborData(6, description->GetPersonalityValue((PersonalityEnum)3) * 100);
    character->SetNeighborData(2, description->GetPersonalityValue((PersonalityEnum)4) * 100);
    character->SetNeighborData(0x30, description->GetArchetype());
    GetMediator()->SetSimState(mSimStates[slot]);
    character->SetThumbnailTexture(mRenderers[slot]->CreateImage((Sim::eImageModelSetType)0, 32, 32, 8, 0));
}
