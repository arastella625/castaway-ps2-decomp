#ifndef GAME_CAS_MORPHUTILITIESINLINE_H
#define GAME_CAS_MORPHUTILITIESINLINE_H

#include "game/cas/CasUtils.h"
#include "game/cas/MorphUtilities.h"

// MorphUtilities.cpp has these as functions; SimModelPart has them inlined.
inline MorphUtilities::MorphUtilities(EIStaticModel **models, Character::eSpecies species)
    : mModels(models), mSpecies(species), mInfo(0)
{
    mInfo = CasUtils::GetBodyPartTypeInfoTableInline();
}

inline MorphUtilities::~MorphUtilities()
{
    mModels = 0;
}

#endif
