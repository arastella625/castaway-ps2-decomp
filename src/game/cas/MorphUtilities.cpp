#include "game/cas/MorphUtilities.h"

#include "game/cas/CasUtils.h"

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
