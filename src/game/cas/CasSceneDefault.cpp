#include "game/cas/CasSceneDefault.h"
#include "engine/manager/EDatasetManager.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/cas/CAFTarget.h"
#include "game/ui/targets/cas/CasMediator.h"
#include "game/ui/targets/tsc6/CELTarget.h"
#include "game/level/EMidLotInstance.h"

const char *CasSceneDefault::GetSceneName() const
{
    return "default";
}

u32 CasSceneDefault::GetRoomModelId() const
{
    return CAS_DEFAULT_ROOM_ID;
}

int CasSceneDefault::GetRoomID() const
{
    return 0;
}

const char *CasSceneDefault::GetAmbientScoreName() const
{
    return "scoreCAS";
}

// Wii: the end of Create-a-Sim. It touches and releases the "openingsequence" dataset, starts
// the fade, makes a CELTarget if there is none, plays the shutter sound and freezes the Sims
// and the lot.
void CasSceneDefault::PlayClosingSequence()
{
    if (mClosing)
        return;
    _datasetman.AddRef("openingsequence", 0, 0);
    _datasetman.EResourceManager::DelRef("openingsequence", 1);
    field_0xf4 = 0.0f;
    mFader.FadeActivate();
    if (!mCELTarget) {
        mCELTarget = new CELTarget;
        mOwnsCELTarget = 1;
    }
    mClosing = 1;
    UIAUDIO::Instance()->PlaySound(kSnapShotSamples);
    CAFTarget *caf = mMediator->GetCAFTarget();
    if (caf)
        caf->FreezeSimAnimations();
    if (mMidLot)
        mMidLot->FreezeAnimation();
}
