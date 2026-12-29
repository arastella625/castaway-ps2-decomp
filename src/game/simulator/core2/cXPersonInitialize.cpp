#define SPRITESLOT_DTOR_DECLARE_ONLY
#include "game/simulator/core2/cXPerson.h"

#include "common/EGlobal.h"
#include "game/ISimInstance.h"
#include "game/animation/AnimatorFactory.h"
#include "game/simulator/core/Motives.h"
#include "game/simulator/core/Neighborhood.h"

extern int sMoodCurvesSetup;         // 0x49233C
extern int sAutonomyConstantsLoaded; // 0x492340  Wii's name

// Wii: what GetAutonomyConstantsClient returns. Only the call below is declared; names ours.
class AutonomyConstantsClient {
public:
    virtual void Slot1();
    virtual void Slot2();
    virtual void UpdateConstants();
};
extern AutonomyConstantsClient sAutonomyConstantsClient; // 0x510438
static inline AutonomyConstantsClient *GetAutonomyConstantsClient() { return &sAutonomyConstantsClient; }

// The two hands, a sprite slot for the balloon, the neighbour's saved data and the animator for
// the kind of Sim.
void cXPerson::Initialize()
{
    cXObject::Initialize();

    mObjectSlots.size(); // the Wii calls it here too, for nothing
    ObjectSlot right;
    right.SetXOffset(1e-8f);
    right.SetHeight(6);
    mObjectSlots.push_back(right);
    ObjectSlot left;
    left.SetXOffset(1e-8f);
    left.SetHeight(6);
    mObjectSlots.push_back(left);
    mVars.WriteVar(0x43, mObjectSlots.size() - 1);

    GetNeighborhood()->LoadPersistentData(this);
    Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(GetPersonData(0xc));
    if (!neighbor->mPerson) {
        SetNeighbor(neighbor);
        neighbor->mPerson = this;
    }

    Globs::pEORGlobals->AllocPersonInstance(this);
    if (!mISimInstance || !mESimPerson) {
        mAnimator = 0;
        return;
    }
    if (IsChimp())
        mAnimator = AnimatorFactory::GetSingleton()->CreateAnimator(AnimatorFactory::kChimp);
    else if (IsBoar())
        mAnimator = AnimatorFactory::GetSingleton()->CreateAnimator(AnimatorFactory::kBoar);
    else if (IsMale())
        mAnimator = AnimatorFactory::GetSingleton()->CreateAnimator(AnimatorFactory::kMale);
    else
        mAnimator = AnimatorFactory::GetSingleton()->CreateAnimator(AnimatorFactory::kFemale);
    mAnimator->Initialize(this);

    SpriteSlot balloon(this);
    balloon.mAltOffset = 0.0f;
    mSpriteSlots.push_back(balloon);
    Globs::pEORGlobals->AllocSpriteRenderer(this);
    mMotiveIncs.reserve(2);
    mMotiveCurves = new MotiveEffects(this);
    if (!sMoodCurvesSetup)
        InitializeMotiveStatics();
    if (!sAutonomyConstantsLoaded)
        GetAutonomyConstantsClient()->UpdateConstants();
    ClearIgnoringObject();
    mIdleLoopCount = -0x8000;
}
