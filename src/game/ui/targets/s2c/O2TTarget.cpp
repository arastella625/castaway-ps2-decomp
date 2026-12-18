#include "game/ui/targets/s2c/O2TTarget.h"
#include "common/EGlobal.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/simulator/core/UIDialogInline.h"
#include "common/StringFunctions.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/AptViewer.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/simulator/core/SoundPlayer.h"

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

void O2TTarget::RestoreAudioOptions()
{
    _globals.mOptionsRecon->mSFXVolume = m_CurrentSFXVolume;
    GetSoundPlayer()->SetOldFXVolume(m_CurrentSFXVolume);
    _globals.mOptionsRecon->mMusicVolume = m_CurrentMusicVolume;
    GetSoundPlayer()->SetMusicVolume(m_CurrentMusicVolume);
    _globals.mOptionsRecon->mAmbientVolume = m_CurrentAmbientVolume;
    GetSoundPlayer()->SetAmbientVolume(m_CurrentAmbientVolume);
    _globals.mOptionsRecon->mVoiceVolume = m_CurrentVoiceVolume;
    GetSoundPlayer()->SetVOXVolume(m_CurrentVoiceVolume);
}

void O2TTarget::OnSaveSettingsDialogClose(int button)
{
    if (button == 0) {
        if (field_0x280)
            field_0x280->CommitMusicSelections();
    } else if (button == 1) {
        if (mTab == 0)
            RestoreAudioOptions();
        else if (mTab == 2)
            RestoreGameOptions();
    }
    UIObjectBase::AptViewer_CallFunction("O2T_SettingsSaveDone", 0, 0, 0, 0);
    field_0x27c = 0;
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

int O2TTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (UIObjectBase::varcmp("O2T_TabName", name)) {
        if (mTab == 0)
            ewcscpy(text, _globals.GetPDAString("header_options_audio"));
        else if (mTab == 2)
            ewcscpy(text, _globals.GetPDAString("header_options_other"));
        else if (mTab == 1)
            ewcscpy(text, _globals.GetPDAString("header_options_music"));
    } else if (UIObjectBase::varcmp("O2T_Vibrate_Text", name)) {
        ewcscpy(text, _globals.GetNewUIString("option_rumble", 0));
    } else if (UIObjectBase::varcmp("O2T_Music_Vol_Text", name)) {
        ewcscpy(text, _globals.GetNewUIString("option_music_volume", 0));
    } else if (UIObjectBase::varcmp("O2T_Invert_DC_Cam_Text", name)) {
        ewcscpy(text, _globals.GetNewUIString("option_invert_camera_dc", 0));
    } else if (UIObjectBase::varcmp("O2T_Sound_FX_Vol_Text", name)) {
        ewcscpy(text, _globals.GetNewUIString("option_sfx_volume", 0));
    } else if (UIObjectBase::varcmp("O2T_Invert_CM_Cam_Text", name)) {
        ewcscpy(text, _globals.GetNewUIString("option_invert_camera", 0));
    } else if (UIObjectBase::varcmp("O2T_Screen_Pos_Text", name)) {
        ewcscpy(text, _globals.GetNewUIString("option_calib_position", 0));
    } else if (UIObjectBase::varcmp("O2T_Free_Will_Text", name)) {
        ewcscpy(text, _globals.GetNewUIString("option_freewill", 0));
    } else if (UIObjectBase::varcmp("O2T_Classic_Free_Will_Text", name)) {
        ewcscpy(text, _globals.GetNewUIString("option_freewill_classic", 0));
    } else if (UIObjectBase::varcmp("O2T_TitleText", name)) {
        const u16 *title = _globals.GetPDAString("main_game_options");
        if (title)
            ewcscpy(text, title);
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// Opens "option_help" unless another dialog, the help itself or screen 0x36 is already up.
void O2TTarget::ShowHelp()
{
    UIScreenManager *screens = _globals.mScreenManager;
    if (field_0x278 || field_0x94 || mHelpDialog.mOpen ||
        screens->IsScreenManaged((UIScreenID)0x36) ||
        _globals.mG2D->IsG2DActiveInline() || _globals.mG2D->IsG2DSpawnedInline())
        return;
    mHelpDialog.SpawnHelpDialog("option_help", 0, true, 0);
}

// Flash's command; the second argument is the tab.
void O2TTarget::SetTopLevelState(const char *a, const char *b)
{
    int tab = AtoI(b);
    mPreviousTab = mTab;
    mTab = tab;
}

// Back to flow state 0x1A, unless a dialog is up.
void O2TTarget::Shutdown(const char *a, const char *b)
{
    if (!field_0x94 && !mHelpDialog.mOpen && !_globals.mG2D->IsG2DActiveInline() &&
        !_globals.mG2D->IsG2DSpawnedInline()) {
        field_0x278 = true;
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1a);
    }
}

f32 O2TTarget::GetScreenXLocal(s8 x)
{
    if (x < 0)
        return (x + 25) * 0.02f;
    return x * 0.02f + 0.5f;
}

s8 O2TTarget::GetScreenXGlobal(f32 x)
{
    if (x < 0.5f)
        return (s8)(int)((1.0f - x * 2.0f) * -25.0f);
    return (s8)(int)((x - 0.5f) * 2.0f * 25.0f + 0.5f);
}

f32 O2TTarget::GetScreenYLocal(s8 y)
{
    if (y < 0)
        return (y + 25) * 0.02f;
    return y * 0.02f + 0.5f;
}

s8 O2TTarget::GetScreenYGlobal(f32 y)
{
    if (y < 0.5f)
        return (s8)(int)((1.0f - y * 2.0f) * -25.0f);
    return (s8)(int)((y - 0.5f) * 2.0f * 25.0f + 0.5f);
}

void O2TTarget::OnSaveGameComplete(bool a)
{
    AptViewer_CallFunction("O2T_GameSaveDone", 0, 0, 0, 0);
    field_0x94 = false;
}

bool O2TTarget::FlashScreenReady()
{
    return _globals.mScreenManager->IsScreenManaged((UIScreenID)0x28) == false;
}
