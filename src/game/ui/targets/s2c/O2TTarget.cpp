#include "game/ui/targets/s2c/O2TTarget.h"
#include "common/EGlobal.h"
#include "game/simulator/core/UIDialogInline.h"
#include "common/StringFunctions.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/ui/core/UIScreenManager.h"

// The options screen (0x28) goes with it. Wii also turns off analog-only navigation, and
// calls DelVisibilityRef where PS2 calls AddVisibilityRef.
O2TTarget::~O2TTarget()
{
    if (mFilter) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    m_pSingletonPtr = 0;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x28);
    UIObjectBaseClean();
    if (field_0x280)
        delete field_0x280;
    field_0x280 = 0;
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "O2TTarget::~O2TTarget");
}

void O2TTarget::RememberAudioOptions()
{
    OptionsRecon *options = _globals.mOptionsRecon;
    m_CurrentAmbientVolume = options->mAmbientVolume;
    m_CurrentVoiceVolume = options->mVoiceVolume;
    m_CurrentSFXVolume = options->mSFXVolume;
    m_CurrentMusicVolume = options->mMusicVolume;
}

void O2TTarget::RememberGameOptions()
{
    OptionsRecon *options = _globals.mOptionsRecon;
    m_bRumbleOn = options->mRumbleOn;
    m_bCameraRotate = options->mCameraRotate;
    m_bCameraRotateDC = options->mCameraRotateDC;
    m_bFreeWill = options->mFreeWill;
    m_bFreeWillClassic = options->mFreeWillClassic;
    m_DelayInitiateFreeWill = options->mDelayInitiateFreeWill;
}

void O2TTarget::RestoreGameOptions()
{
    _globals.mOptionsRecon->mRumbleOn = m_bRumbleOn;
    _globals.mOptionsRecon->mCameraRotate = m_bCameraRotate;
    _globals.mOptionsRecon->mCameraRotateDC = m_bCameraRotateDC;
    _globals.mOptionsRecon->mFreeWill = m_bFreeWill;
    _globals.mOptionsRecon->mFreeWillClassic = m_bFreeWillClassic;
    _globals.mOptionsRecon->mDelayInitiateFreeWill = m_DelayInitiateFreeWill;
}

// "1" shows the wizard's first sprite, anything else its second.
void O2TTarget::StartScreenWizard(const char *a, const char *b)
{
    if (AtoI(b) == 1)
        Install2DObject("O2T_ScreenWizard", 0x788d4620, 0);
    else
        Install2DObject("O2T_ScreenWizard", 0x8d366486, 0);
}

void O2TTarget::ExitScreenWizard(const char *a, const char *b)
{
    Install2DObject("O2T_ScreenWizard", 0x9f93ff74, 0);
}
