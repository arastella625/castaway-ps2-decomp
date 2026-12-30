#include "engine/graphics/EPS2RC.h"

#pragma implementation "engine/graphics/EPS2RC.h"

EPS2RC::~EPS2RC()
{
}

// Raster mode 0x10 says the stage has a texture.
void EPS2RC::Texture(ETexture *texture, int stage)
{
    if (texture)
        mModes.mRasterModes[stage] |= 0x10;
    else
        mModes.mRasterModes[stage] &= ~0x10;
    mTextures.mStages[stage].mTexture = texture;
    mChanged |= 0x28;
}

// Geometry mode 0x8000 can't be turned on from outside.
void EPS2RC::EnableGeometryModes(u32 modes)
{
    mModes.mGeometryModes |= modes & ~0x8000;
    mChanged |= 8;
}

void EPS2RC::DisableGeometryModes(u32 modes)
{
    mModes.mGeometryModes &= ~modes;
    mChanged |= 8;
}

void EPS2RC::SetGeometryModes(u32 modes)
{
    mModes.mGeometryModes = modes & ~0x8000;
    mChanged |= 8;
}

void EPS2RC::EnableRasterModes(u32 modes, int stage)
{
    mModes.mRasterModes[stage] |= modes;
    mChanged |= 8;
}

// Raster mode 0x200 can't be turned off.
void EPS2RC::DisableRasterModes(u32 modes, int stage)
{
    mModes.mRasterModes[stage] &= ~modes | 0x200;
    mChanged |= 8;
}

void EPS2RC::SetRasterModes(u32 modes, int stage)
{
    if (stage > 0)
        modes |= 0x200;
    mModes.mRasterModes[stage] = modes;
    mChanged |= 8;
}

// BUG: nothing stops a third save from writing past the two.
void EPS2RC::SaveState()
{
    mSaved[mNumSaved].mModes = mModes;
    mSaved[mNumSaved].mTextures = mTextures;
    mNumSaved++;
}

void EPS2RC::RestoreState()
{
    mNumSaved--;
    mModes = mSaved[mNumSaved].mModes;
    mTextures = mSaved[mNumSaved].mTextures;
    mChanged |= 0xFF;
}
