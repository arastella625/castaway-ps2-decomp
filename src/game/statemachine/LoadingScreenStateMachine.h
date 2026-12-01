#ifndef GAME_STATEMACHINE_LOADINGSCREENSTATEMACHINE_H
#define GAME_STATEMACHINE_LOADINGSCREENSTATEMACHINE_H

#pragma interface

#include "game/statemachine/StateMachine.h"

class CLoadingScreen {
public:
    // Wii: CLoadingScreen::eLoadingScreenMode. ChangeHouseDemolishHouse starts mode 6.
    enum eLoadingScreenMode {
        LOADING_SCREEN_MODE_0 = 0
    };
};

// Wii: LoadingScreenStateMachine, the loading screen and the iris transition. One instance,
// s_pSM, which the destructor clears. PS2 vtable 0x4BF2A0.
class LoadingScreenStateMachine : public StateMachine {
public:
    void *mLoadingScreen;  // 0x78  Wii GetLoadingScreen
    u32 pad_0x7c;
    void *mIris;           // 0x80
    u32 mReadyToLoad;      // 0x84  Wii IsReadyToLoad
    u32 field_0x88;        // 0x88

    virtual ~LoadingScreenStateMachine();
    virtual void Startup();
    virtual void Update(float seconds);

    u32 IsReadyToLoad() const;
    void StartLoad(CLoadingScreen::eLoadingScreenMode mode, const char *name);
    static void StartingLoad(CLoadingScreen::eLoadingScreenMode mode);

    static LoadingScreenStateMachine *s_pSM;  // 0x492904
};

#endif
