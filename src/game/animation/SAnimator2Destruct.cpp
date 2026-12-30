// SAnimator2's destructor.

#include "game/animation/SAnimator2.h"

#include "engine/manager/EAnimManager.h"
#include "game/ESimsDataManager.h"
#include "game/animation/AwarenessManager.h"
#include "game/animation/SmoothRoute.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core2/cXPerson.h"

// The Sim gets its own look back if it was in a costume. The Interaction and the RoutingSlot are
// members on the Wii; here their destructors are called by hand, because the header only has room
// for them.
SAnimator2::~SAnimator2()
{
    if (mESim && mESim->HasQueuedOperation())
        _simsdataman.FlushCommands();
    mESim->mAnimController.UnsetAllTrackCleanup(1);
    if (mPendingAnimID) {
        _animman.DelRefAsync(mPendingAnimID, 1);
        mPendingAnimID = 0;
        mNumPendingAnims--;
    }
    removeCostume();
    removeAllProps();
    cleanupParticlesImmediate(&mParticles);
    cleanupParticlesImmediate(&mFXParticles);
    clearImpatientIdleAnimation();
    stopIdleOverlay();
    UnloadPendingLongIdleAnim();
    UnloadDCOptionalMotionAnims();
    UnloadSMOptionalMotionAnims();
    ClearLowMotivePendingAnim();
    if (mNonCostumedSimDescription) {
        if (mPerson && mPerson->GetSimDescription())
            ((CasSimDescription *)mPerson->GetSimDescription())->CopyFrom(*mNonCostumedSimDescription);
        delete mNonCostumedSimDescription;
        mNonCostumedSimDescription = 0;
    }
    delete mSmoothRoute;
    mSmoothRoute = 0;
    delete mAwareness;
    mAwareness = 0;
    if (mWaterParticle)
        EndWaterParticleEffect();
    ((Interaction *)mInteraction)->DestroyOutOfLine(2);
    ((Slot *)mRoutingSlot)->Slot::~Slot();
}
