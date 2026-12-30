#include "game/cas/MorphUtilities.h"

#include "engine/resource/ERModel.h"
#include "game/cas/CasUtils.h"
#include "game/level/EIStaticModel.h"

f32 CallFloorf(f32 x) __asm__("floorf"); // 0x35D708

MorphUtilities::MorphUtilities(EIStaticModel **models, Character::eSpecies species)
    : mModels(models), mSpecies(species), mInfo(0)
{
    mInfo = CasUtils::GetBodyPartTypeInfoTableInline();
}

MorphUtilities::~MorphUtilities()
{
    mModels = 0;
}

// The four body shape sliders in the order the events number them; LatticeParam's
// ConvertEventRegionToLatticeParamRegion has the same pairs.
void MorphUtilities::ApplyAllLatticeMorphs(CasSimDescription *description)
{
    if (description) {
        ApplyLattice((CasEventMorphCharacter::eMorphRegion)0,
                     description->GetLatticeMorphValue((Sim::eLatticeMorphRegion)1));
        ApplyLattice((CasEventMorphCharacter::eMorphRegion)1,
                     description->GetLatticeMorphValue((Sim::eLatticeMorphRegion)2));
        ApplyLattice((CasEventMorphCharacter::eMorphRegion)3,
                     description->GetLatticeMorphValue((Sim::eLatticeMorphRegion)3));
        ApplyLattice((CasEventMorphCharacter::eMorphRegion)2,
                     description->GetLatticeMorphValue((Sim::eLatticeMorphRegion)0));
    }
}

// GetLatticeIndex's code, which the game has once as a function and once in each caller. A macro,
// because calling the inline form from the function gives other jumps.
#define LATTICE_INDEX_BODY  \
    switch (lattice) {  \
    case 0:  \
        switch (part) {  \
        case 0x1a:  \
        case 0x1b:  \
        case 0x1c:  \
        case 0x1d:  \
        case 0x1e:  \
        case 0x21:  \
        case 0x22:  \
            return 0;  \
        }  \
        break;  \
    case 1:  \
        switch (part) {  \
        case 0x23:  \
        case 0x27:  \
            return 1;  \
        }  \
        break;  \
    case 2:  \
        switch (part) {  \
        case 0x23:  \
        case 0x27:  \
            return 0;  \
        }  \
        break;  \
    case 3:  \
        switch (part) {  \
        case 0x1a:  \
        case 0x1b:  \
        case 0x1c:  \
        case 0x1e:  \
        case 0x22:  \
            return 1;  \
        case 0x1f:  \
        case 0x24:  \
            return 0;  \
        }  \
        break;  \
    case 4:  \
        switch (part) {  \
        case 0x1f:  \
            return 1;  \
        }  \
        break;  \
    }  \
    return 0;

// Which of a part's lattices belongs to a slider: 1 where the part has a second one.
inline int MorphUtilities::GetLatticeIndexInline(Character::eBodyPart part, LatticeParam::eMorphLattice lattice)
{
    LATTICE_INDEX_BODY
}

int MorphUtilities::GetLatticeIndex(Character::eBodyPart part, LatticeParam::eMorphLattice lattice)
{
    LATTICE_INDEX_BODY
}

// A body slider has two keyframes, thin and wide, on the two sides of the normal value.
// The face sliders have three targets: 0 below the normal value, 1 above it, and 2 at the far
// end, which 1 fades into.
void MorphUtilities::GetSimFacialMorphTargetIndicesAndWeights(f32 value, f32 &weightA, int &indexA,
                                                              f32 &weightB, int &indexB)
{
    indexA = -1;
    weightA = 0.0f;
    indexB = -1;
    weightB = 0.0f;
    if (value >= mInfo->morphTargetRange[0] && value < mInfo->morphTargetNormal) {
        indexA = 0;
        weightA = mInfo->morphTargetNormal - value;
    } else if (value >= mInfo->morphTargetNormal && value < mInfo->morphTargetRange[1]) {
        indexA = 1;
        weightA = value - mInfo->morphTargetNormal;
    } else if (value >= mInfo->morphTargetRange[1] && value <= mInfo->morphTargetRange[2]) {
        indexA = 1;
        weightA = mInfo->morphTargetRange[2] - value;
        indexB = 2;
        weightB = value - mInfo->morphTargetRange[1];
    }
}

void MorphUtilities::GetSimBodyLatticeKeyframeIndicesAndWeights(f32 value, Sim::eLatticeMorphRegion region,
                                                                f32 &weightA, int &indexA, f32 &weightB,
                                                                int &indexB)
{
    indexA = 0;
    indexB = -1;
    weightA = 0.0f;
    weightB = 0.0f;
    if (value >= mInfo->latticeMorphs[region].start && value < mInfo->latticeMorphs[region].forBodyType[0]) {
        indexA = 1;
        weightA = mInfo->latticeMorphs[region].forBodyType[0] - value;
    } else if (value >= mInfo->latticeMorphs[region].forBodyType[0] && value <= mInfo->latticeMorphs[region].end) {
        indexA = 0;
        weightA = value - mInfo->latticeMorphs[region].forBodyType[0];
    }
}

// The head's slider runs through several keyframes. The normal one has no mesh, so it gives -1
// and the later ones move down by one.
void MorphUtilities::GetSimHeadLatticeKeyframeIndicesAndWeights(f32 value, f32 &weightA, int &indexA,
                                                                f32 &weightB, int &indexB)
{
    indexA = -1;
    indexB = -1;
    weightA = 0.0f;
    weightB = 0.0f;
    if (value < mInfo->latticeMorphs[0].start || value > mInfo->latticeMorphs[0].end)
        return;
    indexA = (int)CallFloorf(value);
    weightA = 1.0f - (value - CallFloorf(value));
    if (indexA < mInfo->latticeMorphs[0].lastKeyframe) {
        indexB = indexA + 1;
        weightB = 1.0f - weightA;
    }
    if (indexA == mInfo->latticeMorphs[0].normalKeyframe[0])
        indexA = -1;
    else if (indexA > mInfo->latticeMorphs[0].normalKeyframe[0])
        indexA = indexA - 1;
    if (indexB == mInfo->latticeMorphs[0].normalKeyframe[0])
        indexB = -1;
    else if (indexB > mInfo->latticeMorphs[0].normalKeyframe[0])
        indexB = indexB - 1;
}

void MorphUtilities::ApplyLattice(CasEventMorphCharacter::eMorphRegion region, f32 value)
{
    switch (region) {
    case 2:
        ApplySimHeadLatticeToBodyPart((Character::eBodyPart)0x1d, LatticeParam::MORPH_LATTICE_0, value);
        ApplySimHeadLatticeToBodyPart((Character::eBodyPart)0x1c, LatticeParam::MORPH_LATTICE_0, value);
        ApplySimHeadLatticeToBodyPart((Character::eBodyPart)0x1b, LatticeParam::MORPH_LATTICE_0, value);
        ApplySimHeadLatticeToBodyPart((Character::eBodyPart)0x21, LatticeParam::MORPH_LATTICE_0, value);
        ApplySimHeadLatticeToBodyPart((Character::eBodyPart)0x1a, LatticeParam::MORPH_LATTICE_0, value);
        ApplySimHeadLatticeToBodyPart((Character::eBodyPart)0x1e, LatticeParam::MORPH_LATTICE_0, value);
        ApplySimHeadLatticeToBodyPart((Character::eBodyPart)0x22, LatticeParam::MORPH_LATTICE_0, value);
        break;
    case 0:
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x1a, (Sim::eLatticeMorphRegion)1,
                                      LatticeParam::MORPH_LATTICE_3, value);
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x1e, (Sim::eLatticeMorphRegion)1,
                                      LatticeParam::MORPH_LATTICE_3, value);
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x22, (Sim::eLatticeMorphRegion)1,
                                      LatticeParam::MORPH_LATTICE_3, value);
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x24, (Sim::eLatticeMorphRegion)1,
                                      LatticeParam::MORPH_LATTICE_3, value);
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x1f, (Sim::eLatticeMorphRegion)1,
                                      LatticeParam::MORPH_LATTICE_3, value);
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x1c, (Sim::eLatticeMorphRegion)1,
                                      LatticeParam::MORPH_LATTICE_3, value);
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x1b, (Sim::eLatticeMorphRegion)1,
                                      LatticeParam::MORPH_LATTICE_3, value);
        break;
    case 1:
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x27, (Sim::eLatticeMorphRegion)2,
                                      LatticeParam::MORPH_LATTICE_2, value);
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x23, (Sim::eLatticeMorphRegion)2,
                                      LatticeParam::MORPH_LATTICE_2, value);
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x27, (Sim::eLatticeMorphRegion)2,
                                      LatticeParam::MORPH_LATTICE_1, value);
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x23, (Sim::eLatticeMorphRegion)2,
                                      LatticeParam::MORPH_LATTICE_1, value);
        break;
    case 3:
        ApplySimBodyLatticeToBodyPart((Character::eBodyPart)0x1f, (Sim::eLatticeMorphRegion)3,
                                      LatticeParam::MORPH_LATTICE_4, value);
        break;
    }
}

// Sets the weights of the two keyframes the value lies between and clears the others.
void MorphUtilities::ApplySimHeadLatticeToBodyPart(Character::eBodyPart part, LatticeParam::eMorphLattice lattice,
                                                   f32 value)
{
    int index = GetLatticeIndexInline(part, lattice);
    switch (part) {
    case 0x1a:
    case 0x1b:
    case 0x1c:
    case 0x1d:
    case 0x1e:
    case 0x21:
    case 0x22:
        break;
    default:
        return;
    }
    u8 slot = CasUtils::GetBodyPartIndexInline(part);
    if (!mModels[slot] || !mModels[slot]->mData.mModel)
        return;
    ERModel *model = mModels[slot]->mData.mModel;
    if (model->GetNumLattices() < 1)
        return;
    if (model->GetNumLatticeKeyframes(index) < mInfo->latticeMorphs[0].numKeyframes)
        return;
    if (value < mInfo->latticeMorphs[0].start)
        value = mInfo->latticeMorphs[0].start;
    if (value > mInfo->latticeMorphs[0].end)
        value = mInfo->latticeMorphs[0].end;
    f32 weightA;
    int indexA;
    f32 weightB;
    int indexB;
    indexA = 0;
    indexB = -1;
    weightA = 0.0f;
    weightB = 0.0f;
    GetSimHeadLatticeKeyframeIndicesAndWeights(value, weightA, indexA, weightB, indexB);
    if (indexA >= 0 && (u32)index < (u32)model->GetNumLattices() && indexA < model->GetNumLatticeKeyframes(index))
        model->SetLatticeWeight(index, indexA, weightA);
    if (indexB >= 0 && (u32)index < (u32)model->GetNumLattices() && indexB < model->GetNumLatticeKeyframes(index))
        model->SetLatticeWeight(index, indexB, weightB);
    for (int i = 0; i < model->GetNumLatticeKeyframes(index); i++) {
        if (i != indexA && i != indexB && (u32)index < (u32)model->GetNumLattices()
            && i < model->GetNumLatticeKeyframes(index))
            model->SetLatticeWeight(index, i, 0.0f);
    }
}

// The same for the body's sliders. Returns 1 when a weight was set.
int MorphUtilities::ApplySimBodyLatticeToBodyPart(Character::eBodyPart part, Sim::eLatticeMorphRegion region,
                                                  LatticeParam::eMorphLattice lattice, f32 value)
{
    int index = GetLatticeIndexInline(part, lattice);
    f32 weightA;
    int indexA;
    f32 weightB;
    int indexB;
    indexA = 0;
    indexB = -1;
    weightA = 0.0f;
    weightB = 0.0f;
    int applied = 0;
    u8 slot = CasUtils::GetBodyPartIndexInline(part);
    if (!mModels[slot] || !mModels[slot]->mData.mModel)
        return 0;
    ERModel *model = mModels[slot]->mData.mModel;
    GetSimBodyLatticeKeyframeIndicesAndWeights(value, region, weightA, indexA, weightB, indexB);
    if ((u32)index < (u32)model->GetNumLattices() && indexA < model->GetNumLatticeKeyframes(index)) {
        model->SetLatticeWeight(index, indexA, weightA);
        applied = 1;
    }
    if (indexB >= 0 && (u32)index < (u32)model->GetNumLattices() && indexB < model->GetNumLatticeKeyframes(index)) {
        model->SetLatticeWeight(index, indexB, weightB);
        applied = 1;
    }
    for (int i = 0; i < mInfo->latticeMorphs[region].numKeyframes; i++) {
        if (i != indexA && i != indexB && (u32)index < (u32)model->GetNumLattices()
            && i < model->GetNumLatticeKeyframes(index))
            model->SetLatticeWeight(index, i, 0.0f);
    }
    return applied;
}
