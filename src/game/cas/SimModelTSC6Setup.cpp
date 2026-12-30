// SimModelTSC6's constructor, destructor and answer to a change of one part.

#include "game/cas/SimModelTSC6.h"

#include "game/cas/CasEvent.h"

inline CasEvent::~CasEvent()
{
}

#include "game/cas/CasEvents.h"
#include "game/cas/CasMediatorInline.h"
#include "game/cas/CasSimDescription.h"
#include "common/EGlobal.h"

inline CasEventMorphCharacter::~CasEventMorphCharacter()
{
}

// SimModelPart.cpp has the parts' destructors as functions; ~SimModelTSC6 has them inlined.
inline SimModelPartHead::~SimModelPartHead()
{
}

inline SimModelPartFacialFeature::~SimModelPartFacialFeature()
{
}

inline SimModelPartHair::~SimModelPartHair()
{
}

inline SimModelPartGlasses::~SimModelPartGlasses()
{
}

inline SimModelPartTorso::~SimModelPartTorso()
{
}

inline SimModelPartLowerBody::~SimModelPartLowerBody()
{
}

inline SimModelPartShoes::~SimModelPartShoes()
{
}

inline SimModelPartHat::~SimModelPartHat()
{
}

inline SimModelPartNecklaceEarring::~SimModelPartNecklaceEarring()
{
}

inline SimModelPartArmAccessory::~SimModelPartArmAccessory()
{
}

inline SimModelPartBelt::~SimModelPartBelt()
{
}

inline SimModelPartAddonUpperBody::~SimModelPartAddonUpperBody()
{
}

inline SimModelPartAddonLowerBody::~SimModelPartAddonLowerBody()
{
}

inline SimModelPartSleeves::~SimModelPartSleeves()
{
}

inline SimModelPartUnused::~SimModelPartUnused()
{
}

// The Create-a-Sim skin maps are halved when the smaller in-game textures are used everywhere.
SimModelTSC6::SimModelTSC6()
    : field_0x0(0), mSimDescription(0), mChangingParts(0), mChangingSkinParts(0), mHighResolution(true)
{
    if (_globals.useGameStateTextures)
        gSimPartsMapSizeMultiplier_CAS = 1;
    else
        gSimPartsMapSizeMultiplier_CAS = 2;
    mHead.Init(this, true);
    mFacialFeature.Init(this, true);
    mHair.Init(this, true);
    mGlasses.Init(this, true);
    mTorso.Init(this, true);
    mLowerBody.Init(this, true);
    mShoes.Init(this, true);
    mHat.Init(this, true);
    mNecklaceEarring.Init(this, true);
    mArmAccessory.Init(this, true);
    mBelt.Init(this, true);
    mAddonUpperBody.Init(this, true);
    mAddonLowerBody.Init(this, true);
    mSleeves.Init(this, true);
    mUnused.Init(this, true);
    for (int i = 0; i < 15; i++)
        mParts[i]->SetSimModel(this);
    mSkinParts[0].Init(this, (Sim::eSimPartsMapLocation)0, CasSimDescription::s_SimPartsMapNames[0]);
    mSkinParts[1].Init(this, (Sim::eSimPartsMapLocation)1, CasSimDescription::s_SimPartsMapNames[1]);
    mSkinParts[2].Init(this, (Sim::eSimPartsMapLocation)2, CasSimDescription::s_SimPartsMapNames[2]);
    mSkinParts[3].Init(this, (Sim::eSimPartsMapLocation)3, CasSimDescription::s_SimPartsMapNames[3]);
}

SimModelTSC6::~SimModelTSC6()
{
    Reset();
    if (mChangingParts || mChangingSkinParts)
        DeallocateChangingData();
}

// The case numbers are CasEventChangeCharacter's CharacterPart values, one per thing a screen
// can change. Update's arguments: the part's model is loaded again, its texture, and both.
void SimModelTSC6::HandleEventChangeCharacter(const CasEventChangeCharacter &event, CasMediator *mediator)
{
    switch ((int)event.GetChangeType()) {
    case 0:
    case 1:
        break;
    case 2:
    case 3:
        switch ((int)event.GetPart()) {
        case 0:
        case 1:
        case 3:
            mTorso.Update(true, true, true);
            mSleeves.Update(true, true, true);
            mBelt.Update(true, true, true);
            WeldChangedBodyParts();
            break;
        case 2:
            mTorso.Update(false, true, false);
            mSleeves.Update(false, true, false);
            break;
        case 6:
        case 7:
        case 9:
            mLowerBody.Update(true, true, true);
            WeldChangedBodyParts();
            break;
        case 8:
            mLowerBody.Update(false, true, false);
            break;
        case 10:
        case 12:
            mShoes.Update(true, true, true);
            WeldChangedBodyParts();
            break;
        case 11:
            mShoes.Update(false, true, false);
            break;
        case 13:
        case 14:
        case 17:
            mHair.Update(true, true, true);
            WeldChangedBodyParts();
            break;
        case 15:
            mHair.Update(true, false, true);
            WeldChangedBodyParts();
            break;
        case 16:
            mHair.Update(false, true, false);
            break;
        case 18:
            mHead.Update(true, true, true);
            WeldChangedBodyParts();
            break;
        case 21:
            mFacialFeature.Update(false, true, false);
            break;
        case 19:
        case 20:
        case 22:
            mFacialFeature.Update(true, true, true);
            WeldChangedBodyParts();
            break;
        case 23:
        case 24:
        case 25:
        case 26:
            CompositeAllSkin();
            break;
        case 27:
            mHat.Update(true, true, true);
            mHair.Update(true, true, true);
            WeldChangedBodyParts();
            break;
        case 28:
            mHat.Update(true, false, true);
            WeldChangedBodyParts();
            break;
        case 29:
            mHat.Update(false, true, false);
            break;
        case 30:
            mGlasses.Update(true, true, true);
            WeldChangedBodyParts();
            break;
        case 31:
            mGlasses.Update(false, true, false);
            break;
        case 32:
            mArmAccessory.Update(true, true, true);
            WeldChangedBodyParts();
            break;
        case 33:
            mArmAccessory.Update(true, false, true);
            WeldChangedBodyParts();
            break;
        case 34:
            mArmAccessory.Update(false, true, false);
            break;
        case 35:
            mNecklaceEarring.Update(true, true, true);
            WeldChangedBodyParts();
            break;
        case 36:
            mNecklaceEarring.Update(false, true, false);
            break;
        case 37:
            mBelt.Update(true, true, true);
            WeldChangedBodyParts();
            break;
        case 38:
            mBelt.Update(false, true, false);
            break;
        case 39:
        {
            CasSimDescription &description = GetSimDescriptionRef();
            description.SetBodyTypeMorphValues();
            if (mediator) {
                mediator->PostEventInline(CasEventMorphCharacter(
                    CasEventMorphCharacter::MORPH_REGION_0,
                    description.GetLatticeMorphValue((Sim::eLatticeMorphRegion)1)));
                mediator->PostEventInline(CasEventMorphCharacter(
                    CasEventMorphCharacter::MORPH_REGION_1,
                    description.GetLatticeMorphValue((Sim::eLatticeMorphRegion)2)));
                mediator->PostEventInline(CasEventMorphCharacter(
                    CasEventMorphCharacter::MORPH_REGION_3,
                    description.GetLatticeMorphValue((Sim::eLatticeMorphRegion)3)));
            }
            break;
        }
        case 43:
            CompositeAllSkin();
            break;
        }
        break;
    }
}
