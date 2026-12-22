#include "game/simulator/core/ClothingItem.h"

#include "game/animation/SAnimator2.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/SimBodyPart.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

// A worn item is repaired on its Sim, one step at a time until nothing changes; one in the
// inventory through a body part made from it.
void ClothingItem::RepairToFull()
{
    if (field_0xc != 0) {
        Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(field_0xc);
        if (neighbor) {
            cXPerson *person = neighbor->mPerson;
            if (person) {
                CasSimDescription *description = (CasSimDescription *)person->GetSimDescription();
                if (description) {
                    bool changed = false;
                    bool again;
                    do {
                        again = false;
                        BitFlags<u32> result = description->Repair((Character::eBodyPart)bodyPart);
                        if (result[1] || result[0]) {
                            changed = true;
                            again = true;
                        }
                    } while (again);
                    if (changed && person->mESimPerson)
                        ((ESim *)person->mESimPerson)->UpdateSimModel();
                }
            }
        }
    } else {
        SimBodyPart *part = SimBodyPart::CreateInstance((Character::eBodyPart)bodyPart, isMale);
        part->CopyFromClothingItem(this);
        part->SetClothingItem(this);
        bool again;
        do {
            again = false;
            BitFlags<u32> result = part->Repair();
            if (part && part->GetType() == bodyPart) {
                clothingSetIndex = part->clothingSetIndex;
                field_0x15 = part->styleIndex;
                field_0x16 = part->textureIndex;
                field_0x17 = part->degradationState;
            }
            currentHitPoints = part->GetHitPointsPerDegradationState();
            isDamaged = false;
            if (result[1] || result[0])
                again = true;
        } while (again);
        delete part;
    }
}
