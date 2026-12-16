#include "game/cas/MorphUtilities.h"

#include "game/cas/CasUtils.h"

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

// Which of a part's lattices belongs to a slider: 1 where the part has a second one.
int MorphUtilities::GetLatticeIndex(Character::eBodyPart part, LatticeParam::eMorphLattice lattice)
{
    switch (lattice) {
    case 0:
        switch (part) {
        case 0x1a:
        case 0x1b:
        case 0x1c:
        case 0x1d:
        case 0x1e:
        case 0x21:
        case 0x22:
            return 0;
        }
        break;
    case 1:
        switch (part) {
        case 0x23:
        case 0x27:
            return 1;
        }
        break;
    case 2:
        switch (part) {
        case 0x23:
        case 0x27:
            return 0;
        }
        break;
    case 3:
        switch (part) {
        case 0x1a:
        case 0x1b:
        case 0x1c:
        case 0x1e:
        case 0x22:
            return 1;
        case 0x1f:
        case 0x24:
            return 0;
        }
        break;
    case 4:
        switch (part) {
        case 0x1f:
            return 1;
        }
        break;
    }
    return 0;
}

// A body slider has two keyframes, thin and wide, on the two sides of the normal value.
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
