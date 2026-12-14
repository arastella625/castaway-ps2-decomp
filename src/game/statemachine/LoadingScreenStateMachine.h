#ifndef GAME_STATEMACHINE_LOADINGSCREENSTATEMACHINE_H
#define GAME_STATEMACHINE_LOADINGSCREENSTATEMACHINE_H

#pragma interface

#include "game/statemachine/StateMachine.h"

class ERC;
class TIRTarget;

class CLoadingScreen {
public:
    // Wii: CLoadingScreen::eLoadingScreenMode. The names are ModeToText's debug strings;
    // ChangeHouseDemolishHouse starts mode 6, "To Lot".
    enum eLoadingScreenMode {
        TO_MAIN = 0,
        TO_MAIN_WITH_IRIS = 1,
        TO_PRE_GAME = 2,
        TO_CAS = 3,
        TO_FREEPLAY = 4,
        TO_CAF = 5,
        TO_LOT = 6,
        TO_LOT_WITH_IRIS = 7,
        FROM_CAS = 8
    };

    void Update(float seconds);              // 0x338948
    void DrawTopmost(ERC *erc, float alpha); // 0x338AC8
    // Neither reads an object: static on PS2 or not, the code is the same.
    static const char *ModeToText(eLoadingScreenMode mode); // 0x34D510
    static const u16 *GetLoadString();                      // 0x339258
};

// Wii: LssDummyPrintf, the loading screen's debug print; an empty body on both builds.
void LssDummyPrintf(const char *format, ...); // 0x2721D8
// The same address: LoadingScreenUpdateState::DrawTopmost passes its float in f12 unpromoted,
// which a call through `...` cannot do here (it converts to a soft-float double first). The
// PS2 call site saw a prototype with a float parameter; this second name stands for it.
void LssDummyPrintf(const char *format, float value); // 0x2721D8

// Wii: LoadingScreenStateMachine, the loading screen and the iris transition. One instance,
// s_pSM, which the destructor clears. PS2 vtable 0x4BF2A0.
class LoadingScreenStateMachine : public StateMachine {
public:
    CLoadingScreen *mLoadingScreen; // 0x78  Wii GetLoadingScreen
    u32 pad_0x7c;
    TIRTarget *mIris;      // 0x80  the iris transition movie
    u32 mReadyToLoad;      // 0x84  Wii IsReadyToLoad
    u32 field_0x88;        // 0x88

    virtual ~LoadingScreenStateMachine();
    virtual void Startup();
    virtual void Update(float seconds);

    u32 IsReadyToLoad() const;
    // Wii: IsLoadComplete on the update state reads it, inlined.
    u32 IsLoadComplete() const { return field_0x88; }
    int IsIrisTransitionInComplete();
    // Wii: GetSingleton and GetLoadingScreen, inlined on PS2.
    static LoadingScreenStateMachine *GetSingleton() { return s_pSM; }
    CLoadingScreen *GetLoadingScreen() const { return mLoadingScreen; }
    void StartLoad(CLoadingScreen::eLoadingScreenMode mode, const char *name);
    static void StartingLoad(CLoadingScreen::eLoadingScreenMode mode);

    static LoadingScreenStateMachine *s_pSM;  // 0x492904

    // Wii: LoadFinished and LoadFinishing, inlined on PS2 (TheSimsStartScreenStateMachine::Startup).
    void LoadFinished() { field_0x88 = 1; }
    static void LoadFinishing()
    {
        if (s_pSM)
            s_pSM->LoadFinished();
    }
};

#endif
