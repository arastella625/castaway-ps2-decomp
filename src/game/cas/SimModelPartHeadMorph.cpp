// What the head does with its morph targets. In a file of its own for the jump tables.

#include "game/cas/LatticeParam.h"
#include "game/cas/MorphUtilitiesInline.h"
#include "game/cas/SimModelTSC6Inline.h"

#include "engine/resource/ERModel.h"
#include "game/level/EIStaticModel.h"

// SimModelTSC6Morph.cpp has these as functions.
inline Sim::eMorphTargetRegion SimModelTSC6::GetMorphRegionStartInline(Character::eBodyPart part)
{
    switch (part) {
    case 1:
    case 0x1a:
        return (Sim::eMorphTargetRegion)0;
    case 0x29:
        return (Sim::eMorphTargetRegion)4;
    case 0x2a:
        return (Sim::eMorphTargetRegion)7;
    case 0x2b:
        return (Sim::eMorphTargetRegion)8;
    }
    return (Sim::eMorphTargetRegion)9;
}

inline void SimModelTSC6::UnregisterUserSelectedInline(Character::eBodyPart part, Sim::eMorphTargetRegion region)
{
    if (!GetModelPart(part) || !GetModelPart(part)->mData.mModel)
        return;
    if (region != 9) {
        ERModel *model = (ERModel *)GetModelPart(part)->mData.mModel;
        int start = GetMorphRegionStartInline(part);
        if (start != 9)
            model->UnregisterUserSelectedMorphTargetInRegion(region - start);
    }
}

inline void SimModelTSC6::PromoteCurrentBrowseInline(Character::eBodyPart part, Sim::eMorphTargetRegion region)
{
    if (!GetModelPart(part) || !GetModelPart(part)->mData.mModel)
        return;
    if (region != 9) {
        ERModel *model = (ERModel *)GetModelPart(part)->mData.mModel;
        int start = GetMorphRegionStartInline(part);
        if (start != 9)
            model->PromoteCurrentBrowseMorphTarget(region - start);
    }
}

inline void SimModelTSC6::CopyWeightsInline(Character::eBodyPart part, Sim::eMorphTargetRegion region)
{
    if (!GetModelPart(part) || !GetModelPart(part)->mData.mModel)
        return;
    if (region != 9) {
        ERModel *model = (ERModel *)GetModelPart(part)->mData.mModel;
        int start = GetMorphRegionStartInline(part);
        if (start != 9)
            model->CopyWeightsFromUserSelectedToCurrentBrowse(region - start);
    }
}

inline void SimModelTSC6::UnregisterCurrentBrowseMorphTargets(Character::eBodyPart part)
{
    if (!GetModelPart(part) || !GetModelPart(part)->mData.mModel)
        return;
    ((ERModel *)GetModelPart(part)->mData.mModel)->UnregisterCurrentBrowseMorphTargets();
}

// The player starts on a region: what is on screen becomes what was chosen, and the choice is
// open again.
void SimModelPartHead::SetupPreMorphRegion(Sim::eMorphTargetRegion region)
{
    mModel->UnregisterUserSelectedInline((Character::eBodyPart)GetType(), region);
    mModel->PromoteCurrentBrowseInline((Character::eBodyPart)GetType(), region);
    mModel->UnregisterCurrentBrowseMorphTargets((Character::eBodyPart)GetType());
}

// And leaves it: the targets are loaded again with the weights that were chosen.
void SimModelPartHead::SetupPostMorphRegion(Sim::eMorphTargetRegion region)
{
    mModel->LoadCurrentBrowseMorphTargets((Character::eBodyPart)GetType(), region);
    mModel->CopyWeightsInline((Character::eBodyPart)GetType(), region);
    mModel->UnregisterUserSelectedInline((Character::eBodyPart)GetType(), region);
}

// Builds the face from the description's values. A region at its normal value has no target.
void SimModelPartHead::ApplyMorphTargets(bool a)
{
    if (!mStaticModel || !mStaticModel->mData.mModel || GetModelFlag(2))
        return;
    ERModel *model = (ERModel *)mStaticModel->mData.mModel;
    SetModelFlag(1, true);
    model->mMorphDirty = true;
    model->ResetStripsMorph();
    if (!ClothingSetHasMorphTargets()) {
        model->ApplyLatticesToStripsMorph();
        model->ApplyMorphTargetsToStripsMorph();
        model->BuildDisplayListStripsMorph();
        return;
    }
    CasSimDescription &description = mModel->GetSimDescriptionRef();
    Character::eSpecies species = description.GetSpecies();
    for (u32 region = 0; region <= 3; region++) {
        if (description.GetMorphTargetValue((Sim::eMorphTargetRegion)region)
            != MorphTargetParam::Instance()->GetMorphValNormalInline(species))
            ApplyMorphTargetsToRegion((Sim::eMorphTargetRegion)region,
                                      description.GetMorphTargetValue((Sim::eMorphTargetRegion)region), a);
    }
    model->ApplyLatticesToStripsMorph();
}

// Gives one face region its target meshes for a slider value. When `a` is set they are built
// into the strips at once, else they are kept as the player's choice for the region.
void SimModelPartHead::ApplyMorphTargetsToRegion(Sim::eMorphTargetRegion region, f32 value, bool a)
{
    ERModel *model = (ERModel *)mStaticModel->mData.mModel;
    CasSimDescription &description = mModel->GetSimDescriptionRef();
    Character::eSpecies species = description.GetSpecies();
    EIStaticModel *models[15];
    for (u8 part = 0x1a; part <= 0x28; part++) {
        u8 index = CasUtils::GetBodyPartIndexInline((Character::eBodyPart)part);
        models[index] = GetModelPart((Character::eBodyPart)part);
    }
    MorphUtilities morph(models, species);
    int indexA = -1;
    int indexB = -1;
    f32 weightA = 0.0f;
    f32 weightB = 0.0f;
    morph.GetSimFacialMorphTargetIndicesAndWeights(value, weightA, indexA, weightB, indexB);
    if (weightA == 0.0f)
        indexA = -1;
    if (weightB == 0.0f)
        indexB = -1;
    int count = MorphTargetParam::Instance()->GetNumTargetIndices(species, region);
    ERModel **targets = (ERModel **)MainHeap()->MallocWrapper(count * 4, 0);
    u32 *ids = new u32[count];
    GetMorphTargetResID(region, ids, count);
    int i;
    for (i = 0; i < count; i++)
        targets[i] = 0;
    for (i = 0; i < count; i++) {
        if (ids[i] && (i == indexA || i == indexB))
            targets[i] = model->RegisterCurrentBrowseMorphTarget(ids[i], i);
    }
    f32 scale = description.GetMorphTargetWeightScaleFactor();
    model->ClearCurrentBrowseMorphTargetWeights();
    if (indexA != -1)
        model->SetCurrentBrowseMorphTargetWeight(indexA, weightA, scale);
    if (indexB != -1)
        model->SetCurrentBrowseMorphTargetWeight(indexB, weightB, scale);
    if (a) {
        model->ApplyMorphTargetsToStripsMorph();
        model->UnregisterAllMorphTargets();
    } else {
        model->UnregisterUserSelectedMorphTargetInRegion(region);
        model->PromoteCurrentBrowseMorphTarget(region);
        model->UnregisterCurrentBrowseMorphTargets();
    }
    MainHeap()->Free(targets);
    delete[] ids;
}

// A face slider moved: only the weights of the targets that are loaded change. The four regions
// have the same code in the Wii build too.
void SimModelPartHead::HandleMorphTargetEvent(const CasEventMorphCharacter &event)
{
    if (!mStaticModel || !mStaticModel->mData.mModel)
        return;
    int indexA = -1;
    int indexB = -1;
    f32 weightA = 0.0f;
    f32 weightB = 0.0f;
    switch (event.GetMorphRegion()) {
    case CasEventMorphCharacter::MORPH_REGION_7: {
        EIStaticModel *models[15];
        for (u8 part = 0x1a; part <= 0x28; part++) {
            u8 index = CasUtils::GetBodyPartIndexInline((Character::eBodyPart)part);
            models[index] = GetModelPart((Character::eBodyPart)part);
        }
        MorphUtilities morph(models, mModel->GetSimDescriptionRef().GetSpecies());
        f32 scale = mModel->GetSimDescriptionRef().GetMorphTargetWeightScaleFactor();
        ERModel *model = (ERModel *)mStaticModel->mData.mModel;
        model->ClearCurrentBrowseMorphTargetWeights();
        morph.GetSimFacialMorphTargetIndicesAndWeights(event.GetMorphValue(), weightA, indexA, weightB, indexB);
        if (indexA != -1)
            model->SetCurrentBrowseMorphTargetWeight(indexA, weightA, scale);
        if (indexB != -1)
            model->SetCurrentBrowseMorphTargetWeight(indexB, weightB, scale);
        break;
    }
    case CasEventMorphCharacter::MORPH_REGION_4: {
        EIStaticModel *models[15];
        for (u8 part = 0x1a; part <= 0x28; part++) {
            u8 index = CasUtils::GetBodyPartIndexInline((Character::eBodyPart)part);
            models[index] = GetModelPart((Character::eBodyPart)part);
        }
        MorphUtilities morph(models, mModel->GetSimDescriptionRef().GetSpecies());
        f32 scale = mModel->GetSimDescriptionRef().GetMorphTargetWeightScaleFactor();
        ERModel *model = (ERModel *)mStaticModel->mData.mModel;
        model->ClearCurrentBrowseMorphTargetWeights();
        morph.GetSimFacialMorphTargetIndicesAndWeights(event.GetMorphValue(), weightA, indexA, weightB, indexB);
        if (indexA != -1)
            model->SetCurrentBrowseMorphTargetWeight(indexA, weightA, scale);
        if (indexB != -1)
            model->SetCurrentBrowseMorphTargetWeight(indexB, weightB, scale);
        break;
    }
    case CasEventMorphCharacter::MORPH_REGION_6: {
        EIStaticModel *models[15];
        for (u8 part = 0x1a; part <= 0x28; part++) {
            u8 index = CasUtils::GetBodyPartIndexInline((Character::eBodyPart)part);
            models[index] = GetModelPart((Character::eBodyPart)part);
        }
        MorphUtilities morph(models, mModel->GetSimDescriptionRef().GetSpecies());
        f32 scale = mModel->GetSimDescriptionRef().GetMorphTargetWeightScaleFactor();
        ERModel *model = (ERModel *)mStaticModel->mData.mModel;
        model->ClearCurrentBrowseMorphTargetWeights();
        morph.GetSimFacialMorphTargetIndicesAndWeights(event.GetMorphValue(), weightA, indexA, weightB, indexB);
        if (indexA != -1)
            model->SetCurrentBrowseMorphTargetWeight(indexA, weightA, scale);
        if (indexB != -1)
            model->SetCurrentBrowseMorphTargetWeight(indexB, weightB, scale);
        break;
    }
    case CasEventMorphCharacter::MORPH_REGION_5: {
        EIStaticModel *models[15];
        for (u8 part = 0x1a; part <= 0x28; part++) {
            u8 index = CasUtils::GetBodyPartIndexInline((Character::eBodyPart)part);
            models[index] = GetModelPart((Character::eBodyPart)part);
        }
        MorphUtilities morph(models, mModel->GetSimDescriptionRef().GetSpecies());
        f32 scale = mModel->GetSimDescriptionRef().GetMorphTargetWeightScaleFactor();
        ERModel *model = (ERModel *)mStaticModel->mData.mModel;
        model->ClearCurrentBrowseMorphTargetWeights();
        morph.GetSimFacialMorphTargetIndicesAndWeights(event.GetMorphValue(), weightA, indexA, weightB, indexB);
        if (indexA != -1)
            model->SetCurrentBrowseMorphTargetWeight(indexA, weightA, scale);
        if (indexB != -1)
            model->SetCurrentBrowseMorphTargetWeight(indexB, weightB, scale);
        break;
    }
    }
}
