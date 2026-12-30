#include "game/ui/targets/cas/CAFTarget.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/PlumbBob.h"
#include "game/SimCache.h"
#include "game/UIDB.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/CasSimState.h"
#include "game/cas/SimModelTSC6.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NeighborhoodCustomChar.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"

inline CasListener::~CasListener()
{
}

// When the family is kept (flag 15), each slot's model moves to the neighborhood's cache, so
// the game need not build it again.
CAFTarget::~CAFTarget()
{
    GetSoundPlayer()->SetGameMode(2);
    ShutdownMediator();
    if (mFlags[15]) {
        GetNeighborhood()->GetSimCache()->ClearSimCache();
        for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
            if (mRenderers[i]) {
                SimModelTSC6 *model = mRenderers[i]->GetSimModel();
                int guid = _gd.mCustomChars[i].field_0x24[0];
                model->SetSimDescription(GetNeighborhood()->FindNeighborByGUID(guid)->mSelector->mSimDescription);
                GetNeighborhood()->GetSimCache()->TransferModelToCache(guid, model);
                mRenderers[i]->CharacterModelCached();
            }
        }
    }
    for (u32 i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
        if (mSimStates[i])
            delete mSimStates[i];
        mSimStates[i] = 0;
        if (mRenderers[i])
            delete mRenderers[i];
        mRenderers[i] = 0;
        SetHasCharacterInSlot(i, false);
    }
    delete[] mRenderers;
    delete[] mSimStates;
    delete mPlumbBob;
    mPlumbBob = 0;
    UIDB::UIDBSetInt("CAS_mode", 6);
    UIObjectBaseClean();
    GetSoundPlayer()->PauseMusic();
    UnLoadCAFUIScreen();
    CASTargetTSC6::UnloadGridIconShaders();
    CASTargetTSC6::UnloadIdleAnimations();
}
