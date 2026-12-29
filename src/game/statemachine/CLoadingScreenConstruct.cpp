#include "engine/graphics/E3DWindow.h"
#include "engine/manager/EShaderManager.h"
#include "common/eastl.h"
#include "game/AptParagraph.h"
#include "game/simulator/core/AmbientScorePlayer.h"
#include "game/simulator/utility/BString2.h"
#include "game/statemachine/LoadingScreenStateMachine.h"
#include "game/statemachine/ProfileLoadStages.h"

extern "C" int rand();
extern int s_bDrawPressStart; // 0x5294AC  Wii's name

// The window, the paragraph and the string are members in the game. They are raw storage in the
// header, so they are built by hand here. The jump table keeps this in a file of its own.
CLoadingScreen::CLoadingScreen(eLoadingScreenMode mode, const char *)
{
    ::new ((void *)this) E3DWindow;
    mMode = mode;
    mInitialized = 0;
    mShader = 0;
    mWindowShader = 0;
    mLeafShader = 0;
    field_0x364 = 0;
    mShowText = 0;
    mLoadState = 0;
    mFrames = 0;
    new ((void *)mParagraph) AptParagraph;
    ::new ((void *)mText) BString2;
    mLongLoad = 0;
    mStartTime = 0;
    mStartTime = timeGetTime();
    ProfileLoadStages_LoadingScreenStart(mStartTime);
    s_bDrawPressStart = 0;
    mWindowShader = _shaderman.AddRef(0x149B26BE, 0, 0);
    mLeafShader = _shaderman.AddRef(0xE07ADEFC, 0, 0);
    for (int i = 0; i < 7; i++) {
        mPulses[2 * i] = 0.0f;
        mPulses[2 * i + 1] = 0.0f;
    }
    mPulseTimer = 0.0f;
    mPulse = 0;
    switch (mMode) {
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        mLongLoad = 1;
    case 0:
    case 1:
    case 2:
        mShowText = 1;
        break;
    case 9:
        break;
    }
    if (m_messageNumber == 123456789)
        m_messageNumber = rand() >> 1;
    if (mLongLoad)
        m_messageNumber += 0x11;
    field_0x3b4 = 0;
}

#ifdef NON_MATCHING
#include "common/EGlobal.h"
#include "engine/effects/FrameEffectsManager.h"
#include "game/CameraDirector.h"
#include "game/level/EResource.h"

// Parked: 2 of 83 words differ, the call at the end. The game inlines E3DWindow's destructor
// there, a call of EWindow's with 0, so that destructor must be an implicit one. E3DWindow.h
// declares it, which makes ours a call of 0x402A38 with 2. Without that declaration every word
// is right.
#define RELEASE_RESOURCE(resource) \
    do {                           \
        if (resource) {            \
            (resource)->DelRef();  \
            (resource) = 0;        \
        }                          \
    } while (0)

CLoadingScreen::~CLoadingScreen()
{
    RELEASE_RESOURCE(mShader);
    RELEASE_RESOURCE(mWindowShader);
    RELEASE_RESOURCE(mLeafShader);
    if (_globals.mCameraDirector && _globals.mCameraDirector->mFrameEffects) {
        FrameEffect *effect = _globals.mCameraDirector->mFrameEffects->DepthOfFieldObject();
        if (effect && effect->GetEffectState() != 1)
            effect->Enable(false);
    }
    // Not used, but the check for a division by zero stays in the code.
    u32 seconds = (timeGetTime() - mStartTime) / 1000;
    u32 minutes = seconds / 60;
    ((BString2 *)mText)->~BString2();
    ((AptParagraph *)mParagraph)->AptParagraph::~AptParagraph();
    ((E3DWindow *)this)->E3DWindow::~E3DWindow();
}
#endif
