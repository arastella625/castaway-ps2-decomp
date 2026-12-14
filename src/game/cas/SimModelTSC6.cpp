#include "game/cas/SimModelTSC6.h"
#include "game/cas/SimModelPart.h"
#include "engine/manager/ETextureManager.h"
#include "engine/resource/ERTexture.h"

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

// The part slot comes from the description's GetBodyPartIndex.
SimModelPart *SimModelTSC6::GetSimModelPart(Character::eBodyPart part)
{
    return mParts[GetSimDescriptionRef().GetBodyPartIndex(part)];
}

EIStaticModel *SimModelTSC6::GetModelPart(Character::eBodyPart part)
{
    return mParts[GetSimDescriptionRef().GetBodyPartIndex(part)]->GetModel();
}

BitFlags<u32> *SimModelTSC6::GetModelFlags(Character::eBodyPart part)
{
    return mParts[GetSimDescriptionRef().GetBodyPartIndex(part)]->GetModelFlagsPtr();
}

// Frees the models, then the four skin maps; the next description is made on demand.
void SimModelTSC6::Reset()
{
    DeallocateAllModels();
    DeallocateAllSkinTextures();
    mSimDescription = 0;
    mHighResolution = 1;
}

void SimModelTSC6::DeallocateAllSkinTextures()
{
    for (u32 i = 0; i < 4; i++)
        mSkinParts[i].Deallocate();
}

// Hands the description to every part. A null one changes nothing.
void SimModelTSC6::SetSimDescription(CasSimDescription *description)
{
    if (description) {
        mSimDescription = description;
        for (int i = 0; i < 15; i++)
            mParts[i]->SetSimDescription(*mSimDescription);
    }
}

bool SimModelTSC6::GetModelFlag(Character::eBodyPart part, int flag)
{
    return (*mParts[GetSimDescriptionRef().GetBodyPartIndex(part)]->GetModelFlagsPtr())[flag];
}

void SimTexturePart::Deallocate()
{
    if (mTexture) {
        _textureman.DelRef(mTexture, 0);
        mTexture = 0;
    }
}

SimTexturePart::~SimTexturePart()
{
    Deallocate();
}

// A null model leaves the part as it was.
void SimTexturePart::Init(SimModelTSC6 *model, Sim::eSimPartsMapLocation location, const char *name)
{
    if (model) {
        mModel = model;
        mName = name;
        mLocation = location;
    }
}

ERTexture *SimTexturePart::SwapChangingData(ERTexture *texture)
{
    ERTexture *old = mTexture;
    mTexture = texture;
    return old;
}
