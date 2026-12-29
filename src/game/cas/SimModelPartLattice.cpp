// SimModelPart::ApplyLatticeMorphing, in a file of its own for the jump table.

#include "game/cas/MorphUtilitiesInline.h"
#include "game/cas/SimModelTSC6Inline.h"

#include "game/level/EIStaticModel.h"

// Bends this part and the ones that have to follow it with the body shape sliders. A part whose
// morph data is gone (flag 2) is left out.
void SimModelPart::ApplyLatticeMorphing()
{
    if (!mStaticModel)
        return;
    bool head = false;
    bool torso = false;
    bool arms = false;
    bool legs = false;
    EIStaticModel *models[15];
    for (int i = 0; i < 15; i++)
        models[i] = 0;
    MorphUtilities morph(models, mModel->GetSimDescriptionRef().GetSpecies());
    switch (GetType()) {
    case 0x1a:
    case 0x1b:
    case 0x1c:
    case 0x1d:
    case 0x21:
    case 0x22:
        head = true;
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1a)] = GetModelPart((Character::eBodyPart)0x1a);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1d)] = GetModelPart((Character::eBodyPart)0x1d);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1c)] = GetModelPart((Character::eBodyPart)0x1c);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1b)] = GetModelPart((Character::eBodyPart)0x1b);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x21)] = GetModelPart((Character::eBodyPart)0x21);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x22)] = GetModelPart((Character::eBodyPart)0x22);
        break;
    case 0x1e:
        head = true;
        torso = true;
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1a)] = GetModelPart((Character::eBodyPart)0x1a);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1d)] = GetModelPart((Character::eBodyPart)0x1d);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1c)] = GetModelPart((Character::eBodyPart)0x1c);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1b)] = GetModelPart((Character::eBodyPart)0x1b);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x21)] = GetModelPart((Character::eBodyPart)0x21);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x22)] = GetModelPart((Character::eBodyPart)0x22);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1e)] = GetModelPart((Character::eBodyPart)0x1e);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x24)] = GetModelPart((Character::eBodyPart)0x24);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1f)] = GetModelPart((Character::eBodyPart)0x1f);
        break;
    case 0x24:
        torso = true;
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1e)] = GetModelPart((Character::eBodyPart)0x1e);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x24)] = GetModelPart((Character::eBodyPart)0x24);
        break;
    case 0x23:
    case 0x27:
        arms = true;
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x27)] = GetModelPart((Character::eBodyPart)0x27);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x23)] = GetModelPart((Character::eBodyPart)0x23);
        break;
    case 0x1f:
        torso = true;
        legs = true;
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1f)] = GetModelPart((Character::eBodyPart)0x1f);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1a)] = GetModelPart((Character::eBodyPart)0x1a);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x1e)] = GetModelPart((Character::eBodyPart)0x1e);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x22)] = GetModelPart((Character::eBodyPart)0x22);
        models[CasUtils::GetBodyPartIndexInline((Character::eBodyPart)0x24)] = GetModelPart((Character::eBodyPart)0x24);
        break;
    }
    for (int part = 0x1a; part <= 0x28; part++) {
        u8 index = CasUtils::GetBodyPartIndexInline((Character::eBodyPart)part);
        if (models[index]) {
            SimModelPart *other = GetSimModelPart((Character::eBodyPart)part);
            if (!other->GetModelFlag(2))
                other->SetModelFlag(1, true);
            else
                models[index] = 0;
        }
    }
    if (head)
        morph.ApplyLattice(CasEventMorphCharacter::MORPH_REGION_2,
                           mModel->GetSimDescriptionRef().GetLatticeMorphValue((Sim::eLatticeMorphRegion)0));
    if (torso)
        morph.ApplyLattice(CasEventMorphCharacter::MORPH_REGION_0,
                           mModel->GetSimDescriptionRef().GetLatticeMorphValue((Sim::eLatticeMorphRegion)1));
    if (arms)
        morph.ApplyLattice(CasEventMorphCharacter::MORPH_REGION_1,
                           mModel->GetSimDescriptionRef().GetLatticeMorphValue((Sim::eLatticeMorphRegion)2));
    if (legs)
        morph.ApplyLattice(CasEventMorphCharacter::MORPH_REGION_3,
                           mModel->GetSimDescriptionRef().GetLatticeMorphValue((Sim::eLatticeMorphRegion)3));
}
