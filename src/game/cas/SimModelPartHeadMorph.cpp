// What the head does with its morph targets. In a file of its own for the jump tables.

#include "game/cas/LatticeParam.h"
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
    if (!GetModelPart(part) || !GetModelPart(part)->mModel)
        return;
    if (region != 9) {
        ERModel *model = (ERModel *)GetModelPart(part)->mModel;
        int start = GetMorphRegionStartInline(part);
        if (start != 9)
            model->UnregisterUserSelectedMorphTargetInRegion(region - start);
    }
}

inline void SimModelTSC6::PromoteCurrentBrowseInline(Character::eBodyPart part, Sim::eMorphTargetRegion region)
{
    if (!GetModelPart(part) || !GetModelPart(part)->mModel)
        return;
    if (region != 9) {
        ERModel *model = (ERModel *)GetModelPart(part)->mModel;
        int start = GetMorphRegionStartInline(part);
        if (start != 9)
            model->PromoteCurrentBrowseMorphTarget(region - start);
    }
}

inline void SimModelTSC6::CopyWeightsInline(Character::eBodyPart part, Sim::eMorphTargetRegion region)
{
    if (!GetModelPart(part) || !GetModelPart(part)->mModel)
        return;
    if (region != 9) {
        ERModel *model = (ERModel *)GetModelPart(part)->mModel;
        int start = GetMorphRegionStartInline(part);
        if (start != 9)
            model->CopyWeightsFromUserSelectedToCurrentBrowse(region - start);
    }
}

inline void SimModelTSC6::UnregisterCurrentBrowseMorphTargets(Character::eBodyPart part)
{
    if (!GetModelPart(part) || !GetModelPart(part)->mModel)
        return;
    ((ERModel *)GetModelPart(part)->mModel)->UnregisterCurrentBrowseMorphTargets();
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
    if (!mStaticModel || !mStaticModel->mModel || GetModelFlag(2))
        return;
    ERModel *model = (ERModel *)mStaticModel->mModel;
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
