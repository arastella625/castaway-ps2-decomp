#include "game/cas/SimModelPart.h"
#include "game/cas/SimBodyPart.h"
#include "game/cas/SimModelTSC6.h"
#include "game/level/EIStaticModel.h"
#include "game/level/EResource.h"

// The base class's empty and constant slots.
u32 SimModelPart::GetAltShaderID() const
{
    return 0;
}

int SimModelPart::GetAltBodyPart() const
{
    return GetType();
}

bool SimModelPart::VerifyRequiredModels() const
{
    return true;
}

bool SimModelPart::ClothingSetHasMorphTargets() const
{
    return false;
}

int SimModelPart::GetNumMorphTargetRegions() const
{
    return 0;
}

int SimModelPart::GetMaxNumMorphTargetsInAnyRegion() const
{
    return 0;
}

int SimModelPart::GetNumMorphTargetsInRegion(Sim::eMorphTargetRegion region)
{
    return 0;
}

void SimModelPart::GetMorphTargetResID(Sim::eMorphTargetRegion region, u32 *ids, u32 count)
{
}

void SimModelPart::LoadCurrentBrowseMorphTargets(Sim::eMorphTargetRegion region)
{
}

void SimModelPart::ApplyMorphTargets(bool a)
{
}

void SimModelPart::ApplyMorphTargetsToRegion(Sim::eMorphTargetRegion region, f32 value, bool a)
{
}

void SimModelPart::HandleMorphTargetEvent(const CasEventMorphCharacter &event)
{
}

void SimModelPart::SetupPreMorphRegion(Sim::eMorphTargetRegion region)
{
}

void SimModelPart::SetupPostMorphRegion(Sim::eMorphTargetRegion region)
{
}

SimModelPartHead::~SimModelPartHead()
{
}

int SimModelPartHead::GetType() const
{
    return 0x1a;
}

SimModelPartFacialFeature::~SimModelPartFacialFeature()
{
}

int SimModelPartFacialFeature::GetType() const
{
    return 0x1b;
}

SimModelPartHair::~SimModelPartHair()
{
}

int SimModelPartHair::GetType() const
{
    return 0x1c;
}

SimModelPartGlasses::~SimModelPartGlasses()
{
}

int SimModelPartGlasses::GetType() const
{
    return 0x1d;
}

SimModelPartTorso::~SimModelPartTorso()
{
}

int SimModelPartTorso::GetType() const
{
    return 0x1e;
}

SimModelPartLowerBody::~SimModelPartLowerBody()
{
}

int SimModelPartLowerBody::GetType() const
{
    return 0x1f;
}

SimModelPartShoes::~SimModelPartShoes()
{
}

int SimModelPartShoes::GetType() const
{
    return 0x20;
}

SimModelPartHat::~SimModelPartHat()
{
}

int SimModelPartHat::GetType() const
{
    return 0x21;
}

SimModelPartNecklaceEarring::~SimModelPartNecklaceEarring()
{
}

int SimModelPartNecklaceEarring::GetType() const
{
    return 0x22;
}

SimModelPartArmAccessory::~SimModelPartArmAccessory()
{
}

int SimModelPartArmAccessory::GetType() const
{
    return 0x23;
}

SimModelPartBelt::~SimModelPartBelt()
{
}

int SimModelPartBelt::GetType() const
{
    return 0x24;
}

SimModelPartAddonUpperBody::~SimModelPartAddonUpperBody()
{
}

int SimModelPartAddonUpperBody::GetType() const
{
    return 0x25;
}

SimModelPartAddonLowerBody::~SimModelPartAddonLowerBody()
{
}

int SimModelPartAddonLowerBody::GetType() const
{
    return 0x26;
}

SimModelPartSleeves::~SimModelPartSleeves()
{
}

int SimModelPartSleeves::GetType() const
{
    return 0x27;
}

SimModelPartUnused::~SimModelPartUnused()
{
}

int SimModelPartUnused::GetType() const
{
    return 0x28;
}

SimModelPart::SimModelPart() : mModel(0), mStaticModel(0), mBodyPart(0)
{
}

SimModelPart::~SimModelPart()
{
    Reset();
}

void SimModelPart::Reset()
{
    DeallocateModel();
}

u32 SimModelPart::GetExpectedModelID() const
{
    return mBodyPart->GetModelID();
}

void SimModelPart::SwapChangingData(EIStaticModel *model, BitFlags<u32> flags)
{
    mStaticModel = model;
    mFlags = flags;
}

// The body parts a part's model is welded to, at most `max` of them; the rest of `parts` is
// set to 0x7f. The base has none.
void SimModelPart::GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const
{
    if (max == 0 || parts == 0)
        return;
    for (u32 i = 0; i < max; i++)
        parts[i] = 0x7f;
    count = 0;
}

int SimModelPartHead::GetMaxNumMorphTargetsInAnyRegion() const
{
    return 3;
}

int SimModelPartHead::GetNumMorphTargetsInRegion(Sim::eMorphTargetRegion region)
{
    return 3;
}

int SimModelPartHead::GetNumMorphTargetRegions() const
{
    return 4;
}

bool SimModelPartHead::VerifyRequiredModels() const
{
    return mStaticModel != 0;
}

bool SimModelPartHair::VerifyRequiredModels() const
{
    return mStaticModel != 0;
}

bool SimModelPartTorso::VerifyRequiredModels() const
{
    return mStaticModel != 0;
}

bool SimModelPartLowerBody::VerifyRequiredModels() const
{
    return mStaticModel != 0;
}

bool SimModelPartShoes::VerifyRequiredModels() const
{
    return mStaticModel != 0;
}

void SimModelPartHead::GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const
{
    if (max == 0 || parts == 0)
        return;
    for (u32 i = 0; i < max; i++)
        parts[i] = 0x7f;
    count = 0;
    if (max >= 3) {
        parts[0] = 0x1c;
        count = 1;
        parts[1] = 0x1e;
        count = 2;
        parts[2] = 0x21;
        count = 3;
    }
}

void SimModelPartHair::GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const
{
    if (max == 0 || parts == 0)
        return;
    for (u32 i = 0; i < max; i++)
        parts[i] = 0x7f;
    count = 0;
    if (max >= 2) {
        parts[0] = 0x1a;
        count = 1;
        parts[1] = 0x21;
        count = 2;
    }
}

void SimModelPartTorso::GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const
{
    if (max == 0 || parts == 0)
        return;
    for (u32 i = 0; i < max; i++)
        parts[i] = 0x7f;
    count = 0;
    if (max >= 3) {
        parts[0] = 0x1f;
        count = 1;
        parts[1] = 0x1a;
        count = 2;
        parts[2] = 0x27;
        count = 3;
    }
}

void SimModelPartLowerBody::GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const
{
    if (max == 0 || parts == 0)
        return;
    for (u32 i = 0; i < max; i++)
        parts[i] = 0x7f;
    count = 0;
    if (max >= 2) {
        parts[0] = 0x1e;
        count = 1;
        parts[1] = 0x20;
        count = 2;
    }
}

void SimModelPartShoes::GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const
{
    if (max == 0 || parts == 0)
        return;
    for (u32 i = 0; i < max; i++)
        parts[i] = 0x7f;
    count = 0;
    if (max >= 1) {
        parts[0] = 0x1f;
        count = 1;
    }
}

void SimModelPartHat::GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const
{
    if (max == 0 || parts == 0)
        return;
    for (u32 i = 0; i < max; i++)
        parts[i] = 0x7f;
    count = 0;
    if (max >= 2) {
        parts[0] = 0x1c;
        count = 1;
        parts[1] = 0x1a;
        count = 2;
    }
}

void SimModelPartSleeves::GetWeldableBodyPartConnections(u32 *parts, u32 &count, u32 max) const
{
    if (max == 0 || parts == 0)
        return;
    for (u32 i = 0; i < max; i++)
        parts[i] = 0x7f;
    count = 0;
    if (max >= 1) {
        parts[0] = 0x1e;
        count = 1;
    }
}

// A shader id picked by flag 0 of the Sim's description.
u32 SimModelPartFacialFeature::GetAltShaderID() const
{
    return !mModel->GetSimDescriptionRef().GetFlag(0) ? 0x4CC81175 : 0xB428EA82;
}

// A shader id picked by flag 0 of the Sim's description.
u32 SimModelPartHair::GetAltShaderID() const
{
    return !mModel->GetSimDescriptionRef().GetFlag(0) ? 0x568CA34B : 0x75AD240F;
}

// A shader id picked by flag 0 of the Sim's description.
u32 SimModelPartHat::GetAltShaderID() const
{
    return !mModel->GetSimDescriptionRef().GetFlag(0) ? 0x4CC81175 : 0xB428EA82;
}

// Hair falls back to the head's part type, a hat to the hair's.
int SimModelPartHair::GetAltBodyPart() const
{
    return 0x1A;
}

int SimModelPartHat::GetAltBodyPart() const
{
    return 0x1C;
}

// The resource id of the model loaded now (Wii: GetModel()->GetResId()), or 0.
u32 SimModelPart::GetCurrentModelID() const
{
    if (mStaticModel == 0 || mStaticModel->mData.mModel == 0)
        return 0;
    return mStaticModel->mData.mModel->field_0x8;
}

// The body part this model shows: the description's part of this model's type.
void SimModelPart::SetSimDescription(CasSimDescription &description)
{
    mBodyPart = description.GetBodyPart((Character::eBodyPart)GetType());
}

// Flag 11 means the model is changing: its maps come from the changing set, if any.
ERTexture *SimModelPart::GetQuadrantTexture(Sim::eSimPartsMapLocation location)
{
    if (!mModel)
        return 0;
    return GetModelFlag(11) ? mModel->GetChangingQuadrantTexture(location)
                            : mModel->GetQuadrantTexture(location);
}
