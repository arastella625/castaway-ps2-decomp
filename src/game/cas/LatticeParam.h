#ifndef GAME_CAS_LATTICEPARAM_H
#define GAME_CAS_LATTICEPARAM_H

#include "common/types.h"
#include "game/cas/CasEvents.h"
#include "game/cas/CasSimDescription.h"

namespace Sim {
enum eBodyType { BODY_TYPE_COUNT = 3 };
}

// Wii: LatticeParam, a singleton that holds the body-shape values for each species. The numbers
// come from the first row of Sim::BodyPartTypeInfoTableTSC6. Every getter answers 0 for a species
// that isn't a person (only 0 and 1 are) and for a region past the fourth.
class LatticeParam {
public:
    enum eMorphLattice {
        MORPH_LATTICE_0, // the head
        MORPH_LATTICE_1, // the two parts at 0x23 and 0x27
        MORPH_LATTICE_2,
        MORPH_LATTICE_3,
        MORPH_LATTICE_4  // the lower body
    };

    const CasSimTypeInfo *mInfo; // 0x00

    static LatticeParam *s_instance; // 0x491F28, our name

    inline LatticeParam();
    static LatticeParam *Instance();
    f32 GetMorphValStart(Character::eSpecies species, Sim::eLatticeMorphRegion region) const;
    f32 GetMorphValNormal(Character::eSpecies species, Sim::eLatticeMorphRegion region) const;
    f32 GetMorphValForBodyType(Character::eSpecies species, Sim::eLatticeMorphRegion region,
                               Sim::eBodyType bodyType) const;
    f32 GetMorphValEnd(Character::eSpecies species, Sim::eLatticeMorphRegion region) const;
    // A morph value as the slider's 0 to 1.
    f32 ConvertMorphValToScale(f32 value, Character::eSpecies species, Sim::eLatticeMorphRegion region) const; // 0x133F38
    f32 ConvertScaleToMorphVal(f32 scale, Character::eSpecies species, Sim::eLatticeMorphRegion region) const; // 0x133D48
    Sim::eLatticeMorphRegion
    ConvertEventRegionToLatticeParamRegion(CasEventMorphCharacter::eMorphRegion region) const;
};

// Wii: MorphTargetParam, the same for the face-shape values, which all regions share.
class MorphTargetParam {
public:
    const CasSimTypeInfo *mInfo; // 0x00

    static MorphTargetParam *s_instance; // 0x491F24, our name

    inline MorphTargetParam();
    static MorphTargetParam *Instance();
    f32 GetMorphValStart(Character::eSpecies species, Sim::eMorphTargetRegion region) const;
    f32 GetMorphValNormal(Character::eSpecies species, Sim::eMorphTargetRegion region) const;
    // Wii: a function, inlined on PS2: how many targets a face region has.
    int GetNumTargetIndices(Character::eSpecies species, Sim::eMorphTargetRegion region) const
    {
        switch (species) {
        case 0:
        case 1:
            return mInfo->morphTargetRange.size();
        }
        return 0;
    }
    // GetMorphValNormal, inlined in SimModelPartHead::ApplyMorphTargets.
    f32 GetMorphValNormalInline(Character::eSpecies species) const
    {
        switch (species) {
        case 0:
        case 1:
            return mInfo->morphTargetNormal;
        }
        return 0.0f;
    }
    f32 GetMorphValEnd(Character::eSpecies species, Sim::eMorphTargetRegion region) const;
    f32 GetMorphValRange(Character::eSpecies species, Sim::eMorphTargetRegion region) const;
    f32 ConvertMorphValToScale(f32 value, Character::eSpecies species, Sim::eMorphTargetRegion region) const; // 0x133BC8
    f32 ConvertScaleToMorphVal(f32 scale, Character::eSpecies species, Sim::eMorphTargetRegion region) const; // 0x133A88
    Sim::eMorphTargetRegion
    ConvertEventRegionToMorphTargetParamRegion(CasEventMorphCharacter::eMorphRegion region) const;
};

#endif
