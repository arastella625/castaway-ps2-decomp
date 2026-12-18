#include "game/cas/SimModelTSC6.h"
#include "game/cas/SimModelPart.h"
#include "game/cas/CasEvents.h"
#include "game/cas/MorphUtilities.h"
#include "engine/manager/ETextureManager.h"
#include "engine/graphics/ETextureDef.h"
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

void SimModelTSC6::Init(CasSimDescription *description, bool a)
{
    Reset();
    description->Verify();
    SetHighResolution(a);
    SetSimDescription(description);
}

void SimModelTSC6::SetModelFlag(Character::eBodyPart part, int flag, bool value)
{
    mParts[GetSimDescriptionRef().GetBodyPartIndex(part)]->SetModelFlag(flag, value);
}

void SimModelTSC6::SetAllModels()
{
    for (u8 i = 0; i < 15; i++)
        mParts[i]->Update(true, false, false);
}

// Whether any part's model is not the one its clothing asks for. The caller can have the list:
// the wanted id for each part that differs, -1 for the rest.
bool SimModelTSC6::GetChangedModels(int *changed)
{
    bool any = false;
    if (changed)
        memset(changed, -1, 15 * sizeof(int));
    for (u8 i = 0; i < 15; i++) {
        u32 current = mParts[i]->GetCurrentModelID();
        u32 expected = mParts[i]->GetExpectedModelID();
        if (current != expected) {
            if (changed)
                changed[i] = expected;
            any = true;
        }
    }
    return any;
}

void SimModelTSC6::DeallocateAllModels()
{
    for (u8 i = 0; i < 15; i++)
        mParts[i]->DeallocateModel();
}

void SimModelTSC6::GetPortraitModels(Character::eBodyPart *parts, u32 max, u32 &count)
{
    count = 0;
    for (u8 i = 0; i < 15; i++) {
        if (mParts[i]->GetModelFlag(7) && count < max)
            parts[count++] = (Character::eBodyPart)mParts[i]->GetType();
    }
}

void SimModelTSC6::GetSimHeadModels(Character::eBodyPart *parts, u32 max, u32 &count)
{
    count = 0;
    for (u8 i = 0; i < 15; i++) {
        if (mParts[i]->GetModelFlag(6) && count < max)
            parts[count++] = (Character::eBodyPart)mParts[i]->GetType();
    }
}

void SimModelTSC6::ApplySkinToModels()
{
    for (u8 i = 0; i < 15; i++)
        mParts[i]->ApplySkin();
}

bool SimModelTSC6::BodyPartCanBeMorphedByMorphTargets(Character::eBodyPart part)
{
    return mParts[GetSimDescriptionRef().GetBodyPartIndex(part)]->GetModelFlag(8);
}

bool SimModelTSC6::BodyPartContainsMorphTargets(Character::eBodyPart part)
{
    return mParts[GetSimDescriptionRef().GetBodyPartIndex(part)]->ClothingSetHasMorphTargets();
}

void SimModelTSC6::LoadCurrentBrowseMorphTargets(Character::eBodyPart part,
                                                 Sim::eMorphTargetRegion region)
{
    mParts[GetSimDescriptionRef().GetBodyPartIndex(part)]->LoadCurrentBrowseMorphTargets(region);
}

void SimModelTSC6::CreateSkin(const char *name)
{
    for (u32 i = 0; i < 4; i++)
        mSkinParts[i].Create(name, mHighResolution);
}

void SimModelTSC6::SetupPreMorphRegion(Sim::eMorphTargetRegion region)
{
    for (u8 i = 0; i < 15; i++) {
        if (mParts[i]->GetModelFlag(8))
            mParts[i]->SetupPreMorphRegion(region);
    }
}

void SimModelTSC6::SetupPostMorphRegion(Sim::eMorphTargetRegion region)
{
    for (u8 i = 0; i < 15; i++) {
        if (mParts[i]->GetModelFlag(8))
            mParts[i]->SetupPostMorphRegion(region);
    }
}

// Changes into what the description says: at once, or into the spare set that UseChangingModels
// swaps in.
void SimModelTSC6::ChangeClothing(bool now, bool b)
{
    GetChangedModels(0);
    if (!mSkinParts[0].GetTexture())
        CreateSkin(GetSimDescriptionRef().GetCompositeTextureBaseName().c_str());
    if (now) {
        SetAllModels();
        VerifyRequiredModels();
        ApplyAllLatticeMorphs();
        ApplyAllMorphTargets(b);
        UpdateReweld(b);
        CompositeAllSkin();
    } else {
        if (PrepareChangingModels()) {
            VerifyRequiredModels(mChangingParts);
            ApplyAllLatticeMorphs(mChangingParts);
            ApplyAllMorphTargets(b, mChangingParts);
            UpdateReweld(b, mChangingParts);
        }
        CompositeAllSkin(mChangingSkinParts);
    }
}

// The body's sliders bend every model through a lattice; the face's go to the parts that have
// morph targets.
void SimModelTSC6::HandleEventMorphCharacter(const CasEventMorphCharacter &event)
{
    switch (event.GetMorphRegion()) {
    case 0:
    case 1:
    case 2:
    case 3: {
        EIStaticModel *models[15];
        for (u8 i = 0; i < 15; i++)
            models[i] = mParts[i]->GetModel();
        MorphUtilities morph(models, mSimDescription->GetSpecies());
        morph.ApplyLattice(event.GetMorphRegion(), event.GetMorphValue());
        break;
    }
    case 4:
    case 5:
    case 6:
    case 7:
        for (u8 i = 0; i < 15; i++) {
            if (mParts[i]->GetModelFlag(8))
                mParts[i]->HandleMorphTargetEvent(event);
        }
        break;
    }
}

// The skin maps' sizes in units of 128 pixels, in play and in Create-a-Sim.
extern u16 gSimPartsMapSizeMultiplier_Game;
extern u16 gSimPartsMapSizeMultiplier_CAS;

// What a skin map is made with: 8 bits a pixel and a palette of 256 32-bit colours.
void SimTexturePart::GetSkinTextureDef(ETextureDef &def, bool highRes)
{
    def.mWidth = (highRes ? gSimPartsMapSizeMultiplier_CAS : gSimPartsMapSizeMultiplier_Game) << 7;
    def.mHeight = (highRes ? gSimPartsMapSizeMultiplier_CAS : gSimPartsMapSizeMultiplier_Game) << 7;
    def.mBitsPerPixel = 8;
    def.field_0x14 = 0x100;
    def.field_0x18 = 0;
    def.mFlags |= 0x800;
    def.field_0x19 = 2;
    def.field_0x1b = 0x20;
}
