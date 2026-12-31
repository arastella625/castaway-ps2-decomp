#include "game/cas/LatticeParam.h"

#include "game/cas/CasUtils.h"

inline MorphTargetParam::MorphTargetParam()
{
    mInfo = CasUtils::GetBodyPartTypeInfoTableInline();
}

inline LatticeParam::LatticeParam()
{
    mInfo = CasUtils::GetBodyPartTypeInfoTableInline();
}

MorphTargetParam *MorphTargetParam::Instance()
{
    if (!s_instance)
        s_instance = new MorphTargetParam;
    return s_instance;
}

LatticeParam *LatticeParam::Instance()
{
    if (!s_instance)
        s_instance = new LatticeParam;
    return s_instance;
}

f32 MorphTargetParam::GetMorphValStart(Character::eSpecies species, Sim::eMorphTargetRegion region) const
{
    switch (species) {
    case 0:
    case 1:
        return mInfo->morphTargetRange[0];
    }
    return 0.0f;
}

f32 MorphTargetParam::GetMorphValNormal(Character::eSpecies species, Sim::eMorphTargetRegion region) const
{
    switch (species) {
    case 0:
    case 1:
        return mInfo->morphTargetNormal;
    }
    return 0.0f;
}

f32 MorphTargetParam::GetMorphValEnd(Character::eSpecies species, Sim::eMorphTargetRegion region) const
{
    switch (species) {
    case 0:
    case 1:
        return mInfo->morphTargetRange[2];
    }
    return 0.0f;
}

// PS2 has both getters inlined here.
static inline f32 GetMorphTargetRangeValue(const CasSimTypeInfo *const &info,
                                           Character::eSpecies species, int index)
{
    switch (species) {
    case 0:
    case 1:
        return info->morphTargetRange[index];
    }
    return 0.0f;
}

f32 MorphTargetParam::GetMorphValRange(Character::eSpecies species,
                                       Sim::eMorphTargetRegion region) const
{
    return GetMorphTargetRangeValue(mInfo, species, 2) - GetMorphTargetRangeValue(mInfo, species, 0);
}

Sim::eMorphTargetRegion MorphTargetParam::ConvertEventRegionToMorphTargetParamRegion(
    CasEventMorphCharacter::eMorphRegion region) const
{
    switch (region) {
    case 7:
        return (Sim::eMorphTargetRegion)3;
    case 4:
        return (Sim::eMorphTargetRegion)0;
    case 6:
        return (Sim::eMorphTargetRegion)2;
    case 5:
        return (Sim::eMorphTargetRegion)1;
    }
    return (Sim::eMorphTargetRegion)9;
}

f32 LatticeParam::GetMorphValStart(Character::eSpecies species, Sim::eLatticeMorphRegion region) const
{
    switch (species) {
    case 0:
    case 1:
        switch (region) {
        case 0:
        case 1:
        case 2:
        case 3:
            return mInfo->latticeMorphs[region].start;
        }
        return 0.0f;
    }
    return 0.0f;
}

f32 LatticeParam::GetMorphValNormal(Character::eSpecies species, Sim::eLatticeMorphRegion region) const
{
    switch (species) {
    case 0:
    case 1:
        switch (region) {
        case 0:
        case 1:
        case 2:
        case 3:
            return mInfo->latticeMorphs[region].forBodyType[0];
        }
        return 0.0f;
    }
    return 0.0f;
}

f32 LatticeParam::GetMorphValForBodyType(Character::eSpecies species, Sim::eLatticeMorphRegion region,
                                         Sim::eBodyType bodyType) const
{
    switch (species) {
    case 0:
    case 1:
        switch (region) {
        case 0:
        case 1:
        case 2:
        case 3:
            return mInfo->latticeMorphs[region].forBodyType[bodyType];
        }
        return 0.0f;
    }
    return 0.0f;
}

f32 LatticeParam::GetMorphValEnd(Character::eSpecies species, Sim::eLatticeMorphRegion region) const
{
    switch (species) {
    case 0:
    case 1:
        switch (region) {
        case 0:
        case 1:
        case 2:
        case 3:
            return mInfo->latticeMorphs[region].end;
        }
        return 0.0f;
    }
    return 0.0f;
}

Sim::eLatticeMorphRegion LatticeParam::ConvertEventRegionToLatticeParamRegion(
    CasEventMorphCharacter::eMorphRegion region) const
{
    switch (region) {
    case 0:
        return (Sim::eLatticeMorphRegion)1;
    case 1:
        return (Sim::eLatticeMorphRegion)2;
    case 2:
        return (Sim::eLatticeMorphRegion)0;
    case 3:
        return (Sim::eLatticeMorphRegion)3;
    }
    return (Sim::eLatticeMorphRegion)5;
}

// PS2 has the getters inlined here too.
static inline f32 GetLatticeStart(const CasSimTypeInfo *const &info, Character::eSpecies species, int region)
{
    switch (species) {
    case 0:
    case 1:
        switch (region) {
        case 0:
        case 1:
        case 2:
        case 3:
            return info->latticeMorphs[region].start;
        }
        return 0.0f;
    }
    return 0.0f;
}

static inline f32 GetLatticeEnd(const CasSimTypeInfo *const &info, Character::eSpecies species, int region)
{
    switch (species) {
    case 0:
    case 1:
        switch (region) {
        case 0:
        case 1:
        case 2:
        case 3:
            return info->latticeMorphs[region].end;
        }
        return 0.0f;
    }
    return 0.0f;
}

f32 LatticeParam::ConvertScaleToMorphVal(f32 scale, Character::eSpecies species, Sim::eLatticeMorphRegion region) const
{
    f32 range = GetLatticeEnd(mInfo, species, region) - GetLatticeStart(mInfo, species, region);
    f32 value = scale * range + GetLatticeStart(mInfo, species, region);
    if (value < GetLatticeStart(mInfo, species, region))
        value = GetLatticeStart(mInfo, species, region);
    else if (value > GetLatticeEnd(mInfo, species, region))
        value = GetLatticeEnd(mInfo, species, region);
    return value;
}

f32 MorphTargetParam::ConvertScaleToMorphVal(f32 scale, Character::eSpecies species, Sim::eMorphTargetRegion region) const
{
    f32 range = GetMorphTargetRangeValue(mInfo, species, 2) - GetMorphTargetRangeValue(mInfo, species, 0);
    f32 value = scale * range + GetMorphTargetRangeValue(mInfo, species, 0);
    if (value < GetMorphTargetRangeValue(mInfo, species, 0))
        value = GetMorphTargetRangeValue(mInfo, species, 0);
    else if (value > GetMorphTargetRangeValue(mInfo, species, 2))
        value = GetMorphTargetRangeValue(mInfo, species, 2);
    return value;
}

// The scale, 0 to 1, of a value between the region's start and its end.
static inline f32 MorphValToScale(const CasSimTypeInfo *const &info, f32 value, Character::eSpecies species, int region)
{
    f32 start = GetLatticeStart(info, species, region);
    f32 range = GetLatticeEnd(info, species, region) - GetLatticeStart(info, species, region);
    return (value - start) / range;
}

// The original tests the division twice before it returns it; a macro, as the divisions show.
#define LATTICE_SCALE \
    (value - GetLatticeStart(mInfo, species, region)) / (GetLatticeEnd(mInfo, species, region) - GetLatticeStart(mInfo, species, region))

f32 LatticeParam::ConvertMorphValToScale(f32 value, Character::eSpecies species, Sim::eLatticeMorphRegion region) const
{
    return LATTICE_SCALE >= 0.0f ? (LATTICE_SCALE <= 1.0f ? MorphValToScale(mInfo, value, species, region) : 1.0f) : 0.0f;
}

f32 MorphTargetParam::ConvertMorphValToScale(f32 value, Character::eSpecies species, Sim::eMorphTargetRegion region) const
{
    f32 start = GetMorphTargetRangeValue(mInfo, species, 0);
    f32 range = GetMorphTargetRangeValue(mInfo, species, 2) - GetMorphTargetRangeValue(mInfo, species, 0);
    f32 scale =
        (value - start) / range;
    if (scale < 0.0f)
        return 0.0f;
    if (scale > 1.0f)
        scale = 1.0f;
    return scale;
}
