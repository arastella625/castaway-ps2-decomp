#include "game/cas/SimModelPart.h"
#include "game/cas/SimBodyPart.h"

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
