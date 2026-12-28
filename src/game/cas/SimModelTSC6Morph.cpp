#include "game/cas/SimModelTSC6.h"

#include "engine/resource/ERModel.h"
#include "game/level/EIStaticModel.h"

// The first of a part's morph target regions: they are numbered across the whole Sim, and each
// model counts its own from 0. The head's start at 0; 9 means the part has none.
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

Sim::eMorphTargetRegion SimModelTSC6::GetMorphRegionStart(Character::eBodyPart part)
{
    return GetMorphRegionStartInline(part);
}

// What the player settled on for a region goes back to nothing.
void SimModelTSC6::UnregisterUserSelectedMorphTargetsInRegion(Character::eBodyPart part,
                                                              Sim::eMorphTargetRegion region)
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

// The choice on screen becomes the one the player settled on.
void SimModelTSC6::PromoteCurrentBrowseMorphTargets(Character::eBodyPart part,
                                                    Sim::eMorphTargetRegion region)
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

// And the other way round.
void SimModelTSC6::CopyWeightsFromUserSelectedToCurrentBrowse(Character::eBodyPart part,
                                                              Sim::eMorphTargetRegion region)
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
