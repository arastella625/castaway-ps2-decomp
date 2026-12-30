#include "game/level/EILightUtil.h"
#include "game/level/EIPointLight.h"

// Each Setup loads -FLT_MAX and FLT_MAX from its own pair of constants. They stand in the game's
// .rodata as they do in this file: the type names of the header above, the three
// pairs in this order, then EISpotLight's type name; each class's RegisterType brings its name. So
// the order of the includes and the functions matters to the rebuild.

void EIPointAmbLight::Setup()
{
    EBound3 bounds(0.0f);
    if (mHasFalloff) {
        bounds.Compute(mPos, mFalloffEnd);
    } else {
        bounds.mMin = EVec3(-FLT_MAX);
        bounds.mMax = EVec3(FLT_MAX);
    }
    SetBoundsInline(this, bounds);
}

void EIPointLight::Setup()
{
    EBound3 bounds(0.0f);
    if (mHasFalloff) {
        bounds.Compute(mPos, mFalloffEnd);
    } else {
        bounds.mMin = EVec3(-FLT_MAX);
        bounds.mMax = EVec3(FLT_MAX);
    }
    SetBoundsInline(this, bounds);
}

void EIPortalPointLight::Setup()
{
    EBound3 bounds(0.0f);
    if (mHasFalloff) {
        EVec3 pos;
        GetPosition(pos);
        bounds.Compute(pos, mFalloffEnd);
    } else {
        bounds.mMin = EVec3(-FLT_MAX);
        bounds.mMax = EVec3(FLT_MAX);
    }
    SetBoundsInline(this, bounds);
}

#include "game/level/EISpotLight.h"
