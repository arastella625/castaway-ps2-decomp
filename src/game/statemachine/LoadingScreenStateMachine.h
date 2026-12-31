#ifndef GAME_STATEMACHINE_LOADINGSCREENSTATEMACHINE_H
#define GAME_STATEMACHINE_LOADINGSCREENSTATEMACHINE_H

#pragma interface

#include "base/core/engine/dependencies/EAHeap.h"
#include "game/statemachine/StateMachine.h"
#include "game/ui/targets/tsc6/TIRTarget.h"

class ERC;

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

    u8 pad_0x0[0x350] __attribute__((aligned(16)));
    int mInitialized;                        // 0x350  InitAsync sets it, DrawTopmost waits for it. Name ours
    eLoadingScreenMode mMode;                // 0x354
    class EResource *mShader;                // 0x358  the destructor lets go of the three
    class EResource *mWindowShader;          // 0x35c  0x149B26BE
    class EResource *mLeafShader;            // 0x360  0xE07ADEFC. Names ours, all three
    int field_0x364;                         // 0x364
    int mShowText;                           // 0x368  DrawTopmost writes the text with it. Name ours
    int mLoadState;                          // 0x36c  3 once Update has called InitAsync. Name ours
    int mFrames;                             // 0x370  Update counts them. Name ours
    u8 mParagraph[0x3c];                     // 0x374  an AptParagraph
    u8 mText[4];                             // 0x3b0  a BString2
    int field_0x3b4;                         // 0x3b4
    int mLongLoad;                           // 0x3b8  set from mode 3 on. Name ours
    u32 mStartTime;                          // 0x3bc  timeGetTime's. Name ours
    f32 mPulseTimer;                         // 0x3c0  names ours, all three: every 0.75 the next
    int mPulse;                              // 0x3c4  of 14 is set to 1, and all fade with time
    f32 mPulses[14];                         // 0x3c8
    // vptr                                     0x400  IrisTransitionOutState::Update deletes
    //                                          the screen through it

    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0); }
    CLoadingScreen(eLoadingScreenMode mode, const char *name); // 0x338608
    virtual ~CLoadingScreen();                                 // 0x3387F8
    void operator delete(void *block) { MainHeap()->Free(block); }
    void Update(float seconds);              // 0x338948
    void InitAsync();                        // Wii's name, inlined on PS2
    void DrawTopmost(ERC *erc, float alpha); // 0x338AC8
    static int m_messageNumber; // 0x49ADF8  Wii's name: which of the messages is shown
    // It doesn't read the object: static on PS2 or not, the code is the same.
    static const char *ModeToText(eLoadingScreenMode mode); // 0x34D510
    const u16 *GetLoadString();                             // 0x339258  DrawTopmost passes the object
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
    CLoadingScreen::eLoadingScreenMode mMode; // 0x7c  StartLoad stores it. Name ours
    TIRTarget *mIris;      // 0x80  the iris transition movie
    u32 mReadyToLoad;      // 0x84  Wii IsReadyToLoad
    u32 field_0x88;        // 0x88
    u32 pad_0x8c[6];       // initContinue allocates 0xA4 bytes

    LoadingScreenStateMachine(int id, int machineId); // 0x269D20
    virtual ~LoadingScreenStateMachine();
    virtual void Startup();
    virtual void Update(float seconds);

    u32 IsReadyToLoad() const;
    // Wii: IsLoadComplete on the update state reads it, inlined.
    u32 IsLoadComplete() const { return field_0x88; }
    int IsIrisTransitionInComplete();
    // Wii keeps these as functions (IsIrisTransitionInComplete, IsIrisTransitionOutComplete,
    // IsIrisLoaded, IsIrisTransitionInProgress, IrisTransitionIn and Out, CreateIris, DeleteIris,
    // LoadStarted, DeleteLoadingScreen); PS2 inlines them in the iris states.
    int IsIrisTransitionInCompleteInline()
    {
        if (GetCurStateId() == 1)
            return 1;
        if (mIris)
            return mIris->IsTransitionInDone();
        return 0;
    }
    int IsIrisTransitionOutComplete()
    {
        if (mIris)
            return mIris->IsTransitionOutDone();
        return 0;
    }
    int IsIrisLoaded()
    {
        if (mIris)
            return mIris->IsLoaded();
        return 0;
    }
    int IsIrisTransitionInProgress()
    {
        if (mIris)
            return mIris->IsInTransition();
        return 0;
    }
    void IrisTransitionIn()
    {
        if (mIris)
            mIris->TransitionIn();
    }
    void IrisTransitionOut()
    {
        if (mIris)
            mIris->TransitionOut();
    }
    void CreateIris()
    {
        if (!mIris)
            mIris = new TIRTarget;
    }
    void DeleteIris()
    {
        if (mIris) {
            delete mIris;
            mIris = 0;
        }
    }
    void CreateLoadingScreen(const char *name)
    {
        if (!mLoadingScreen)
            mLoadingScreen = new CLoadingScreen(mMode, name);
    }
    void LoadStarted() { mReadyToLoad = 0; }
    void DeleteLoadingScreen()
    {
        if (mLoadingScreen) {
            delete mLoadingScreen;
            mLoadingScreen = 0;
            mReadyToLoad = 0;
        }
    }
    // Wii: GetSingleton and GetLoadingScreen, inlined on PS2.
    static LoadingScreenStateMachine *GetSingleton() { return s_pSM; }
    CLoadingScreen *GetLoadingScreen() const { return mLoadingScreen; }
    void StartLoad(CLoadingScreen::eLoadingScreenMode mode, const char *name);
    static void StartingLoad(CLoadingScreen::eLoadingScreenMode mode);

    static LoadingScreenStateMachine *s_pSM;  // 0x492904

    // Wii: IsLoading, LoadInProgress and IsFadedIn, inlined on PS2, and StartingLoad's body,
    // which PreGameSetupState::Update inlines where others call its copy.
    int IsLoading() const
    {
        int loading = 0;
        if (GetCurStateId() != 0 || mReadyToLoad)
            loading = 1;
        return loading;
    }
    static int LoadInProgress()
    {
        if (s_pSM)
            return s_pSM->IsLoading();
        return 0;
    }
    static int LoadInProgressOutOfLine(); // 0x2704F8, H2DTarget::ShouldH2DBeVisible's
    static int IsFadedIn() { return GetSingleton()->IsIrisTransitionInComplete(); }
    static void StartingLoadInline(CLoadingScreen::eLoadingScreenMode mode)
    {
        if (s_pSM)
            s_pSM->StartLoad(mode, 0);
    }

    // Wii: LoadFinished and LoadFinishing. LoadFinished is inlined on PS2. LoadFinishing is out
    // of line at 0x2704D8 for its eight callers there, and inlined in the states below
    // (TheSimsStartScreenStateMachine::Startup), which call this twin.
    void LoadFinished() { field_0x88 = 1; }
    static void LoadFinishing();
    static void LoadFinishingInline()
    {
        if (s_pSM)
            s_pSM->LoadFinished();
    }
};

#endif
