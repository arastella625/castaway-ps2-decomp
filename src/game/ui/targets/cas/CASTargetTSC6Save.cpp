// The map's iterators are built and copied by calls here, as the game does.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#include "game/ui/targets/cas/CASTargetTSC6.h"

#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/UIDB.h"
#include "game/cas/CasMediator.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/CasSimState.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NeighborhoodCustomChar.h"
#include "game/simulator/core/NghResFile.h"

// Saves the slot's Sim over the family's Sim it came from, found by its neighbour id in modes 1
// and 11, and replaces the neighbourhood's own data in the modes that edit a Sim in the game.
void CASTargetTSC6::SaveSimToFamilySlot(int slot)
{
    int index = 0;
    if (field_0xb8->GetCasMode() == 1 || field_0xb8->GetCasMode() == 11) {
        int id = UIDB::UIDBGetInt("CAS_neighborID");
        for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
            if (_gd.mCustomChars[i].GetNeighborID() == id) {
                index = i;
                break;
            }
        }
    }
    _gd.mCustomChars[index].SetSimInSlot(true);
    ENeighborhoodCustomChar *character = &_gd.mCustomChars[index];
    if (field_0xb8->GetCasMode() == 0) {
        const u16 *firstName = UIDB::UIDBGetString("Player1FirstName");
        const u16 *lastName = UIDB::UIDBGetString("Player1LastName");
        ewcsncpy(character->GetCustomSimDescription()->firstName, firstName, 32);
        character->GetCustomSimDescription()->firstName[31] = 0;
        ewcsncpy(character->GetCustomSimDescription()->lastName, lastName, 32);
        character->GetCustomSimDescription()->lastName[31] = 0;
    }
    if (!mSimStates[slot])
        return;
    CasSimDescription *description = mSimStates[slot]->GetSimDescription();
    if (description) {
        character->GetCustomSimDescription()->CopyFrom(*description);
        if (field_0xb8->GetCasMode() == 0 || field_0xb8->GetCasMode() == 3) {
            character->SetNeighborData(0, 0);
            character->SetNeighborData(5, description->GetPersonalityValue((PersonalityEnum)0) * 100);
            character->SetNeighborData(1, description->GetPersonalityValue((PersonalityEnum)1) * 100);
            character->SetNeighborData(4, description->GetPersonalityValue((PersonalityEnum)2) * 100);
            character->SetNeighborData(6, description->GetPersonalityValue((PersonalityEnum)3) * 100);
            character->SetNeighborData(2, description->GetPersonalityValue((PersonalityEnum)4) * 100);
            character->SetNeighborData(0x30, description->GetArchetype());
        }
    }
    character->SetThumbnailTexture(mRenderers[slot]->CreateImage((Sim::eImageModelSetType)0, 32, 32, 8, 0));
    switch (field_0xb8->GetCasMode()) {
    case 3:
    case 7:
    case 10:
        return;
    }
    if (_globals.InNPCEditorBasedToolMode())
        return;
    int id = _gd.mCustomChars[index].GetNeighborID();
    Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(id);
    if (!neighbor)
        return;
    int number = neighbor->GetFamily()->GetNumber();
    _gd.ReplaceSimData(id, slot == 0 && number == 1, index, slot);
}
