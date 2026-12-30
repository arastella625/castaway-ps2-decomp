#include "game/simulator/core2/cXPerson.h"

#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/Lot.h"
#include "game/statemachine/ELiveMode.h"

using namespace InteractorModule;

// 0x1AFA38. Whether the Sim may choose its own actions now; 2 during the intro camera. The
// player's Sim may only when its interactor is autonomous, other selectable Sims only with
// global 0x2F set. The result is 64 bits wide: with an int GCC drops the second `li v0, 1` of
// the free-will case, since the comparison left the same value there.
long cXPerson::TestAutonomy(bool &full)
{
    full = false;
    if (!IsInWorldOutOfLine())
        return 0;
    if (_gd.mLoadInfo->field_0xc)
        return 2;
    if (!GetPersonData(0x11))
        return 0;
    s16 autonomy = GetSimulator()->GetGlobal(0x27);
    switch (autonomy) {
    case 0:
        return 0;
    case 1:
        full = true;
        return 1;
    }
    if (!IsPet() || _globals.mEnablePlayerSelectablePets) {
        InteractorManager *manager = InteractorManager::GetSingleton();
        if (!manager->IsInitialized())
            return 0;
        DirectInteractor *interactor = (DirectInteractor *)manager->GetPlayerInteractor(0, 0);
        if (interactor && _globals.mPlayerPerson == this) {
            if (!interactor->mAutonomous)
                return 0;
        } else if (GetSimulator()->GetGlobal(0x2f) == 0) {
            if (IsSelectableByPlayer())
                return 0;
        }
    }
    full = true;
    return 1;
}
