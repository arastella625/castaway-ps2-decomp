#include "game/ui/targets/s2c/O2TTarget.h"
#include "common/EGlobal.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/simulator/core/UIDialogInline.h"
#include "common/StringFunctions.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EVibrate.h"
#include "game/UIDB.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/AptViewer.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/simulator/core/SoundPlayer.h"

// 4 of 940 words differ: s5 and s6, which hold the upper halves of "O2T_screen_y"'s and
// "O2T_ambience_vol"'s addresses, trade places. Naming either or both strings, or all twelve that
// are installed twice, or the two free will ones as arrays changes nothing.
#ifdef NON_MATCHING
O2TTarget::O2TTarget(int flowRequest)
    : mMovieExists(false), mTab(0), mPreviousTab(0), field_0x94(false), field_0x98(0), field_0x9c(0),
      field_0xa0(0), field_0xa4(0), field_0x274(0), field_0x278(false), field_0x27c(false),
      field_0x280(new MSSTarget), field_0x284(false)
{
    m_pSingletonPtr = this;
    UI_OBJECT_FUNCTORS(O2TTarget);
    mBankName = "O2TTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x19);
    InstallGetVariableCommand("O2T_exists");
    InstallGetVariableCommand("O2T_sfx_vol");
    InstallGetVariableCommand("O2T_sfx_step");
    InstallGetVariableCommand("O2T_music_vol");
    InstallGetVariableCommand("O2T_music_step");
    InstallGetVariableCommand("O2T_screen_x");
    InstallGetVariableCommand("O2T_screen_x_step");
    InstallGetVariableCommand("O2T_screen_y");
    InstallGetVariableCommand("O2T_screen_y_step");
    InstallGetVariableCommand("O2T_Free_Will");
    InstallGetVariableCommand("O2T_Classic_Free_Will");
    InstallGetVariableCommand("O2T_invert_cam_rot");
    InstallGetVariableCommand("O2T_Get_Cam_Rot_DC");
    InstallGetVariableCommand("O2T_CancelEnabled");
    InstallGetVariableCommand("O2T_ambience_step");
    InstallGetVariableCommand("O2T_ambience_vol");
    InstallGetVariableCommand("O2T_voice_step");
    InstallGetVariableCommand("O2T_voice_vol");
    InstallGetVariableCommand("O2T_Vibrate");
    InstallGetVariableCommand("O2T_Invert_CC_Cam");
    InstallGetVariableCommand("O2T_Invert_DC_Cam");
    InstallGetVariableCommand("O2T_Time_Delay");
    InstallSetVariableCommand("O2T_Change_Main_State");
    InstallSetVariableCommand("O2T_Close_Screen");
    InstallSetVariableCommand("O2T_sfx_vol");
    InstallSetVariableCommand("O2T_music_vol");
    InstallSetVariableCommand("O2T_screen_x");
    InstallSetVariableCommand("O2T_screen_y");
    InstallSetVariableCommand("O2T_CurrTab");
    InstallSetVariableCommand("O2T_TabsReady");
    InstallSetVariableCommand("O2T_ShowHelp");
    InstallSetVariableCommand("O2T_Invert_CC_Cam");
    InstallSetVariableCommand("O2T_Vibrate");
    InstallSetVariableCommand("O2T_Free_Will");
    InstallSetVariableCommand("O2T_Classic_Free_Will");
    InstallSetVariableCommand("O2T_voice_vol");
    InstallSetVariableCommand("O2T_ambience_vol");
    InstallSetVariableCommand("O2T_Invert_DC_Cam");
    InstallSetVariableCommand("O2T_ScreenWizard");
    InstallSetVariableCommand("O2T_ScreenWizardExit");
    InstallSetVariableCommand("O2T_Quit_Game");
    InstallSetVariableCommand("O2T_SettingsSave");
    InstallSetVariableCommand("O2T_Time_Delay");
    InstallGetLocalizableCommand("O2T_TabName");
    InstallGetLocalizableCommand("O2T_Vibrate_Text");
    InstallGetLocalizableCommand("O2T_Music_Vol_Text");
    InstallGetLocalizableCommand("O2T_Invert_DC_Cam_Text");
    InstallGetLocalizableCommand("O2T_Sound_FX_Vol_Text");
    InstallGetLocalizableCommand("O2T_Invert_CM_Cam_Text");
    InstallGetLocalizableCommand("O2T_Screen_Pos_Text");
    InstallGetLocalizableCommand("O2T_Free_Will_Text");
    InstallGetLocalizableCommand("O2T_Classic_Free_Will_Text");
    InstallGetLocalizableCommand("O2T_TitleText");
    Install2DObject("O2T_titleIcon", 0x236750B6, 0);
    Install2DObject("O2T_ScreenWizard", 0x788D4620, 0);
    Install2DObject("O2T_ScreenWizard2", 0x8D366486, 0);
    InstallAudio("O2T_UI_BROWSE_KBD_SAMPLE", 0xCB2FA7CD);
    InstallAudio("O2T_UI_LEVEL_ADJUST_SAMPLE", 0xB837EAF4);
    InstallAudio("O2T_UI_CANCEL_SAMPLE", 0x2AAFF358);
    InstallAudio("O2T_UI_SELECT_SAMPLE", 0x374BDCEA);
    InstallAudio("O2T_UI_BACK_SAMPLE", 0x48AE94F);
    InstallAudio("O2T_SndTabChanged", 0x93914889);
    InstallAudio("O2T_SndError", 0x2AAFF358);
    InstallAudio("O2T_OpenPanel", 0x649E20F6);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x28);
    RememberAudioOptions();
    RememberGameOptions();
    mFilter = pushAptButtonFilterALL("O2TTarget");
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "O2TTarget::O2TTarget");
}
#endif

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

static const char sLoaded[] = "loaded";
static const char sZero[] = "0";
static const char sOne[] = "1";

// Flash's commands and the options' new values.
//
// 379 words to the game's 383. The game copies AtoF's result to $f2 before each of the four
// volume products, where ours works in $f0, and it keeps this in $s1 and the name in $s0, where
// ours has them the other way round. Tried: a local for each volume, one for all four, an inline
// helper with the product and one with the rounding, both orders of the product and of the sum.
#ifdef NON_MATCHING
void O2TTarget::SetVariable(const char *name, const char *value)
{
    if (varcmp("O2T_Change_Main_State", name)) {
        SetTopLevelState(name, value);
    } else if (varcmp("O2T_ScreenWizard", name)) {
        StartScreenWizard(name, value);
    } else if (varcmp("O2T_ScreenWizardExit", name)) {
        ExitScreenWizard(name, value);
    } else if (varcmp("O2T_Quit_Game", name)) {
        if (!field_0x278 && !mHelpDialog.mOpen && !_globals.mG2D->IsG2DActiveInline() &&
            !_globals.mG2D->IsG2DSpawnedInline()) {
            _globals.field_0x4b8 = 0;
            field_0x94 = true;
            AptViewer_CallFunction("O2T_GameSaveStart", 0, 0, 0, 0);
            UIDB::UIDBSetInt("MEM_source", 7);
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1f);
        }
    } else if (varcmp("O2T_TabsReady", name)) {
        UpdateShaders(name, value);
    } else if (varcmp("O2T_CurrTab", name)) {
        int tab = AtoI(value);
        mPreviousTab = mTab;
        if (tab == 0) {
            mTab = 0;
            RememberAudioOptions();
        } else if (tab == 2) {
            mTab = 2;
            RememberGameOptions();
        } else if (tab == 1) {
            mTab = 1;
            if (field_0x280) {
                field_0x280->ResetSelection();
                field_0x280->RememberMusicSelections();
            }
        }
        UpdateShaders(name, value);
    } else if (varcmp("O2T_SettingsSave", name)) {
        OnStateChange();
    } else if (varcmp("O2T_ShowHelp", name)) {
        ShowHelp();
    } else if (varcmp("O2T_voice_vol", name)) {
        GetSoundPlayer()->SetVOXVolume((int)(AtoF(value) * 10.0f + 0.5f));
    } else if (varcmp("O2T_ambience_vol", name)) {
        GetSoundPlayer()->SetAmbientVolume((int)(AtoF(value) * 10.0f + 0.5f));
    } else if (varcmp("O2T_Close_Screen", name)) {
        if (field_0x284) {
            delete this;
        } else {
            field_0x27c = true;
            Shutdown(name, value);
        }
    } else if (varcmp("O2T_sfx_vol", name)) {
        GetSoundPlayer()->SetOldFXVolume((int)(AtoF(value) * 10.0f + 0.5f));
    } else if (varcmp("O2T_music_vol", name)) {
        GetSoundPlayer()->SetMusicVolume((int)(AtoF(value) * 10.0f + 0.5f));
    } else if (varcmp("O2T_screen_x", name)) {
        _globals.mOptionsRecon->mScreenXOffset = GetScreenXGlobal(AtoF(value));
        _globals.UseOptionsScreenAdjustXY();
    } else if (varcmp("O2T_screen_y", name)) {
        _globals.mOptionsRecon->mScreenYOffset = GetScreenYGlobal(AtoF(value));
        _globals.UseOptionsScreenAdjustXY();
    } else if (varcmp("O2T_Vibrate", name)) {
        bool rumble = AtoI(value) != 0;
        _globals.mOptionsRecon->mRumbleOn = rumble;
        if (rumble) {
            u8 pad = _pCtrlMan->GetPlayerControllerIndex();
            Globs::pEORGlobals->mVibrate->VibrateAll(pad, 1.0f, 1.0f, 0.1f, 0.1f);
        }
    } else if (varcmp("O2T_Free_Will", name)) {
        _globals.mOptionsRecon->mFreeWill = AtoI(value) != 0;
    } else if (varcmp("O2T_Classic_Free_Will", name)) {
        _globals.mOptionsRecon->mFreeWillClassic = AtoI(value) != 0;
    } else if (varcmp("O2T_Invert_CC_Cam", name)) {
        _globals.mOptionsRecon->mCameraRotate = AtoI(value) != 0;
    } else if (varcmp("O2T_Invert_DC_Cam", name)) {
        _globals.mOptionsRecon->mCameraRotateDC = AtoI(value) != 0;
    } else if (varcmp("O2T_Time_Delay", name)) {
        int delay = AtoI(value);
        if (delay >= 0 && delay <= 100)
            _globals.mOptionsRecon->mDelayInitiateFreeWill = delay;
    }
}
#endif

int O2TTarget::GetVariable(const char *name)
{
    char *text = (char *)SimsAptMalloc(0x20);
    text[0] = 0;
    if (varcmp("O2T_exists", name)) {
        mMovieExists = true;
        strcpy(text, sLoaded);
    } else if (varcmp("O2T_ambience_step", name)) {
        SPRINTF_FLOAT(text, "%f", 0.1f);
    } else if (varcmp("O2T_ambience_vol", name)) {
        SPRINTF_FLOAT(text, "%f", _globals.mOptionsRecon->GetAmbientVolume() * 0.1f);
    } else if (varcmp("O2T_Time_Delay", name)) {
        Sprintf(text, "%d", *(s8 *)&_globals.mOptionsRecon->mDelayInitiateFreeWill);
    } else if (varcmp("O2T_voice_step", name)) {
        SPRINTF_FLOAT(text, "%f", 0.1f);
    } else if (varcmp("O2T_voice_vol", name)) {
        SPRINTF_FLOAT(text, "%f", _globals.mOptionsRecon->GetVoiceVolume() * 0.1f);
    } else if (varcmp("O2T_Invert_CC_Cam", name)) {
        Sprintf(text, "%d", _globals.mOptionsRecon->mCameraRotate ? 1 : 0);
    } else if (varcmp("O2T_Invert_DC_Cam", name)) {
        Sprintf(text, "%d", _globals.mOptionsRecon->mCameraRotateDC ? 1 : 0);
    } else if (varcmp("O2T_sfx_vol", name)) {
        SPRINTF_FLOAT(text, "%f", _globals.mOptionsRecon->GetSFXVolume() * 0.1f);
    } else if (varcmp("O2T_sfx_step", name)) {
        SPRINTF_FLOAT(text, "%f", 0.1f);
    } else if (varcmp("O2T_music_vol", name)) {
        SPRINTF_FLOAT(text, "%f", _globals.mOptionsRecon->GetMusicVolume() * 0.1f);
    } else if (varcmp("O2T_music_step", name)) {
        SPRINTF_FLOAT(text, "%f", 0.1f);
    } else if (varcmp("O2T_screen_x", name)) {
        SPRINTF_FLOAT(text, "%f", GetScreenXLocal(_globals.mOptionsRecon->mScreenXOffset));
    } else if (varcmp("O2T_screen_x_step", name)) {
        SPRINTF_FLOAT(text, "%f", 0.02f);
    } else if (varcmp("O2T_screen_y", name)) {
        SPRINTF_FLOAT(text, "%f", GetScreenYLocal(_globals.mOptionsRecon->mScreenYOffset));
    } else if (varcmp("O2T_screen_y_step", name)) {
        SPRINTF_FLOAT(text, "%f", 0.02f);
    } else if (varcmp("O2T_Vibrate", name)) {
        Sprintf(text, "%d", _globals.mOptionsRecon->mRumbleOn ? 1 : 0);
    } else if (varcmp("O2T_invert_cam_rot", name)) {
        Sprintf(text, "%d", _globals.mOptionsRecon->mCameraRotate ? 1 : 0);
    } else if (varcmp("O2T_Get_Cam_Rot_DC", name)) {
        Sprintf(text, "%d", _globals.mOptionsRecon->mCameraRotateDC ? 1 : 0);
    } else if (varcmp("O2T_Free_Will", name)) {
        Sprintf(text, "%d", _globals.mOptionsRecon->mFreeWill ? 1 : 0);
    } else if (varcmp("O2T_Classic_Free_Will", name)) {
        Sprintf(text, "%d", _globals.mOptionsRecon->mFreeWillClassic ? 1 : 0);
    } else if (varcmp("O2T_CancelEnabled", name)) {
        if (field_0x94 || mHelpDialog.mOpen || _globals.mG2D->IsG2DActiveInline() ||
            _globals.mG2D->IsG2DSpawnedInline())
            strcpy(text, sZero);
        else
            strcpy(text, sOne);
    }
    strlen(text);
    return (int)text;
}

void O2TTarget::OnStateChange()
{
    if (field_0x27c || _globals.mG2D->IsG2DActiveInline() || _globals.mG2D->IsG2DSpawnedInline())
        return;
    if (mTab == 0) {
        if (AudioOptionsModified() && !field_0x27c)
            SpawnSaveSettingsDialog();
        else
            AptViewer_CallFunction("O2T_SettingsSaveDone", 0, 0, 0, 0);
    } else if (mTab == 2) {
        if (GameOptionsModified() && !field_0x27c)
            SpawnSaveSettingsDialog();
        else
            AptViewer_CallFunction("O2T_SettingsSaveDone", 0, 0, 0, 0);
    } else if (mTab == 1) {
        bool modified = field_0x280 ? field_0x280->MusicSelectionsModified() : false;
        if (modified && !field_0x27c) {
            cSoundPlayer *player = GetSoundPlayer();
            if (player) {
                player->SetGameMode(1);
                player->SetGameMode(6);
            }
            SpawnSaveSettingsDialog();
        } else {
            AptViewer_CallFunction("O2T_SettingsSaveDone", 0, 0, 0, 0);
        }
    } else {
        AptViewer_CallFunction("O2T_SettingsSaveDone", 0, 0, 0, 0);
    }
}

void O2TTarget::UpdateShaders(const char *a, const char *b)
{
    int tab = AtoI(b);
    if (tab == 0) {
        Install2DObject("O2T_TabIcon0", 0xf1285ff3, 0);
        Install2DObject("O2T_TabIcon1", 0x6b3ccb78, 0);
        Install2DObject("O2T_TabIcon2", 0x29b3aeee, 0);
    } else if (tab == 1) {
        Install2DObject("O2T_TabIcon0", 0xbe13dfa7, 0);
        Install2DObject("O2T_TabIcon1", 0xf282c727, 0);
        Install2DObject("O2T_TabIcon2", 0x29b3aeee, 0);
    } else if (tab == 2) {
        Install2DObject("O2T_TabIcon0", 0xbe13dfa7, 0);
        Install2DObject("O2T_TabIcon1", 0x6b3ccb78, 0);
        Install2DObject("O2T_TabIcon2", 0x6e910274, 0);
    }
}

bool O2TTarget::AudioOptionsModified()
{
    OptionsRecon *options = _globals.mOptionsRecon;
    if (options->GetSFXVolume() == m_CurrentSFXVolume &&
        options->GetMusicVolume() == m_CurrentMusicVolume &&
        options->GetAmbientVolume() == m_CurrentAmbientVolume &&
        options->GetVoiceVolume() == m_CurrentVoiceVolume)
        return false;
    return true;
}

bool O2TTarget::GameOptionsModified()
{
    OptionsRecon *options = _globals.mOptionsRecon;
    if (options->mRumbleOn == m_bRumbleOn && options->mCameraRotate == m_bCameraRotate &&
        options->mCameraRotateDC == m_bCameraRotateDC && options->mFreeWill == m_bFreeWill &&
        options->mFreeWillClassic == m_bFreeWillClassic &&
        *(s8 *)&options->mDelayInitiateFreeWill == *(s8 *)&m_DelayInitiateFreeWill)
        return false;
    return true;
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
