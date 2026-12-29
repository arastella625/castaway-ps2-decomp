#ifndef GAME_CAS_MORPHUTILITIES_H
#define GAME_CAS_MORPHUTILITIES_H

#include "common/types.h"
#include "game/cas/CasEvents.h"
#include "game/cas/LatticeParam.h"

class EIStaticModel;

// Wii: MorphUtilities, a helper built on the stack around a Sim's models. It bends the meshes
// with the body-shape lattices.
class MorphUtilities {
public:
    EIStaticModel **mModels;     // 0x00  one per body part index
    Character::eSpecies mSpecies; // 0x04
    const CasSimTypeInfo *mInfo; // 0x08

    MorphUtilities(EIStaticModel **models, Character::eSpecies species); // 0x146BD8
    ~MorphUtilities();                                                   // 0x146C60
    void ApplyAllLatticeMorphs(CasSimDescription *description);          // 0x146C88
    void ApplyLattice(CasEventMorphCharacter::eMorphRegion region, f32 value); // 0x1341D8
    void ApplySimHeadLatticeToBodyPart(Character::eBodyPart part,
                                       LatticeParam::eMorphLattice lattice, f32 value); // 0x134400
    int ApplySimBodyLatticeToBodyPart(Character::eBodyPart part, Sim::eLatticeMorphRegion region,
                                      LatticeParam::eMorphLattice lattice, f32 value); // 0x134700
    // Wii's names: which lattice keyframes a slider value falls between and how much of each.
    void GetSimBodyLatticeKeyframeIndicesAndWeights(f32 value, Sim::eLatticeMorphRegion region, f32 &weightA,
                                                    int &indexA, f32 &weightB, int &indexB); // 0x134AE8
    void GetSimHeadLatticeKeyframeIndicesAndWeights(f32 value, f32 &weightA, int &indexA, f32 &weightB,
                                                    int &indexB); // 0x134BD0
    void GetSimFacialMorphTargetIndicesAndWeights(f32 value, f32 &weightA, int &indexA, f32 &weightB,
                                                  int &indexB); // 0x1349D8
    inline int GetLatticeIndexInline(Character::eBodyPart part, LatticeParam::eMorphLattice lattice);
    int GetLatticeIndex(Character::eBodyPart part, LatticeParam::eMorphLattice lattice); // 0x146D58
};

#endif
