#include "game/cas/SimModelTSC6.h"

int SimModelTSC6::IsHighResolution()
{
    return mHighResolution;
}

Character::eBodyPart SimModelTSC6::GetBodyPartInRenderOrder(u32 index)
{
    return s_simBodyPartRenderOrder[index];
}

// The lower body: the one part every Sim has.
Character::eBodyPart SimModelTSC6::GetAlwaysPresentBodyPart() const
{
    return (Character::eBodyPart)0x1f;
}

Character::eBodyPart SimModelTSC6::GetBodyPartStart()
{
    return (Character::eBodyPart)0x1a;
}

Character::eBodyPart SimModelTSC6::GetBodyPartEnd()
{
    return (Character::eBodyPart)0x28;
}

int SimModelTSC6::GetNumBodyParts()
{
    return 15;
}

// All but the unused part.
int SimModelTSC6::GetNumRenderableBodyParts()
{
    return 14;
}

CasSimDescription *SimModelTSC6::GetSimDescription()
{
    return mSimDescription;
}

void SimModelTSC6::SetHighResolution(bool high)
{
    mHighResolution = high;
}

void SimModelTSC6::UpdateReweld(bool a)
{
    UpdateReweld(a, mParts);
}

bool SimModelTSC6::VerifyRequiredModels()
{
    return VerifyRequiredModels(mParts);
}

void SimModelTSC6::ApplyAllLatticeMorphs()
{
    ApplyAllLatticeMorphs(mParts);
}

void SimModelTSC6::DeallocateMorphResources()
{
    DeallocateMorphResources(mParts);
}

void SimModelTSC6::ApplyAllMorphTargets(bool a)
{
    ApplyAllMorphTargets(a, mParts);
}

void SimModelTSC6::CompositeAllSkin()
{
    CompositeAllSkin(mSkinParts);
}

void SimModelTSC6::CompositeSkinPart(u8 index)
{
    if (index < 4)
        mSkinParts[index].Composite();
}
