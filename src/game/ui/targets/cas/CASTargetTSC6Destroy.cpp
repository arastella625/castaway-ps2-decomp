#include "game/ui/targets/cas/CASTargetTSC6.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/UIDB.h"
#include "game/cas/CasMediator.h"
#include "game/cas/CasScene.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/CasSimState.h"
#include "game/cas/ReleaseMacros.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/ui/core/UIScreenManager.h"

inline CasListener::~CasListener()
{
}

// Wii: UIScreenManager's test before it lets a screen go, inlined.
static inline void UnloadManagedScreen(UIScreenManager *manager, UIScreenID screen)
{
    if (manager->IsScreenManaged(screen) && !manager->IsUIScreenMarkedForUnloading(screen))
        manager->UnloadUIScreen(screen);
}

// The music and the shared icons stay when the Create-a-Family screen is still behind this one.
CASTargetTSC6::~CASTargetTSC6()
{
    while (!IsShutdown())
        ;
    UnloadManagedScreen(_globals.mScreenManager, (UIScreenID)0x1b);
    UIObjectBaseClean();
    if (!_gd.mCAFTarget)
        GetSoundPlayer()->PauseMusic();
    if (_gd.field_0x48)
        UIDB::UIDBSetInt("CAS_mode", 0);
    if (!_gd.mCAFTarget) {
        UnloadGridIconShaders();
        UnloadIdleAnimations();
    }
    for (int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++) {
        if (mSimStates[i])
            delete mSimStates[i];
        mSimStates[i] = 0;
        if (mRenderers[i])
            delete mRenderers[i];
        mRenderers[i] = 0;
        SetHasCharacterInSlot(i, false);
    }
    delete[] mRenderers;
    mRenderers = 0;
    delete[] mSimStates;
    mSimStates = 0;
    delete field_0xb8;
    field_0xb8 = 0;
    RELEASE_INTERFACE(mScene);
}
