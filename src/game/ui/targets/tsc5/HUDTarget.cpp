#include "game/GameData.h"
#include "engine/manager/EFontManager.h"
#include "game/simulator/core/Motives.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core/Lot.h"
#include "game/CameraDirector.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/ActionMenuInline.h"
#include "game/UIDB.h"
#include "game/statemachine/StateMachineFlow.h"
#include "base/core/ewcs.h"
#include "game/EHouse.h"
#include "game/ui/core/UIQDTarget.h"

// Simulator core (Wii: GetJobHUDControlName(short)); the HUD control functions call it and
// drop the result.
const char *GetJobHUDControlName(s16 id); // 0x23D9C0

// Wii: tutorialStage, a file static there (tutorialStage$42522), and tutorialLockTable, the
// lock bits of each stage from -1, read by GetTutorialLocks(int stage). Bit 0 locks the HUD.
extern int tutorialStage;           // 0x499994
extern u32 tutorialLockTable[8];    // 0x4CFF08

inline u32 GetTutorialLocks(int stage)
{
    u32 locks = 0;
    int i = stage + 1;
    if (i < 8)
        locks = tutorialLockTable[i];
    return locks;
}

inline void HUDTarget::ShowHUDInline()
{
    if (GetTutorialLocks(mTutorialStage) & 1)
        return;
    if (mHUDEnabled) {
        UpdateClock();
        if (!mHUDHidden)
            _gpAptViewer->NewCallFunction("showHud", 0, 0, 0);
    }
}

inline void HUDTarget::HideHUDInline() const
{
    if (GetTutorialLocks(mTutorialStage) & 1)
        return;
    if (mHUDEnabled && mHUDHidden == 2)
        _gpAptViewer->NewCallFunction("hideHud", 0, 0, 0);
}

// RequestHUD's body, which ManageHUD inlines.
inline int HUDTarget::RequestHUDInline(s16 mode, s16 subMode, s16 param)
{
    if (mHUDMode == mode && mHUDSubMode == subMode)
        return 1;
    if (mode)
        mHUDParam = param;
    else
        mHUDParam = 0;
    mHUDMode = mode;
    mHUDSubMode = mHUDMode ? subMode : 0;
    char paramText[16];
    char modeText[16];
    Sprintf(paramText, "%d", mHUDParam);
    Sprintf(modeText, "%d", mHUDMode);
    _gpAptViewer->NewCallFunction("setHUDMode", 0, 0, 2, paramText, modeText);
    return 1;
}

inline void HUDTarget::UpdateTutorialLocksInline()
{
    int stage = tutorialStage;
    int changed = stage != mTutorialStage;
    mTutorialStage = stage;
    if (changed && stage == 1)
        ShowHUDInline();
}

void HUDTarget::SetVariable(const char *name, const char *value)
{
    SetPlayerVariable(name, value);
}

int HUDTarget::GetVariable(const char *name)
{
    return GetPlayerVariable(name);
}

int HUDTarget::GetLocalizable(const char *name)
{
    return GetPlayerLocalizable(name);
}

// The HUD's filter on the player's controller, at priority 100, holds commands 0x27 and 0x28.
void HUDTarget::AttachControllers()
{
    EController *controller = _pCtrlMan->GetPlayerController();
    mButtonFilter = controller->AddFilter(0, "HUDTarget::AttachControllers", 100);
    controller->AddCmdToFilter(mButtonFilter, 0x27);
    controller->AddCmdToFilter(mButtonFilter, 0x28);
}

void HUDTarget::ReleaseControllers()
{
    if (mButtonFilter != 0) {
        _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex())->RemoveFilter(mButtonFilter);
        mButtonFilter = 0;
    }
}

// Wii's bodies: the PS2 keeps only the name lookup, whose result is dropped.
int HUDTarget::AddHUDControl(s16 type, s16 instance, s16 &control) const
{
    control = type;
    GetJobHUDControlName(type);
    return 1;
}

int HUDTarget::RemoveHUDControl(s16 instance, s16 control) const
{
    GetJobHUDControlName(control);
    return 1;
}

void HUDTarget::CloseMenu(bool a)
{
    ActionMenu *menu = mHud->mActionMenu;
    if (menu)
        menu->CloseMenuInline(a);
}

// Wii's body: the movie's setHUDMode gets the parameter and the mode.
int HUDTarget::RequestHUD(s16 mode, s16 subMode, s16 param)
{
    if (mHUDMode == mode && mHUDSubMode == subMode)
        return 1;
    if (mode)
        mHUDParam = param;
    else
        mHUDParam = 0;
    mHUDMode = mode;
    mHUDSubMode = mHUDMode ? subMode : 0;
    char paramText[16];
    char modeText[16];
    Sprintf(paramText, "%d", mHUDParam);
    Sprintf(modeText, "%d", mHUDMode);
    _gpAptViewer->NewCallFunction("setHUDMode", 0, 0, 2, paramText, modeText);
    return 1;
}

void HUDTarget::OnPlayerHUDShow()
{
    mPlayerHUDState = 2;
    UpdateActivePlayer(true);
}

void HUDTarget::OnPlayerHUDHide()
{
    mPlayerHUDState = 0;
    InstallHUDIcons();
}

void HUDTarget::OnPlayerHUDHideStart()
{
    ActionMenu *menu = mHud->mActionMenu;
    if (menu)
        menu->CloseMenuInline(false);
    if (!ShouldHUDBeVisible())
        UpdateActivePlayer(false);
    mPlayerHUDState = 1;
}

void HUDTarget::OnHUDShow() const
{
}

void HUDTarget::OnHUDHideStart() const
{
}

void HUDTarget::OnHUDHide()
{
}

void HUDTarget::UpdateActivePlayer(bool attach) const
{
    cXPerson *person = _globals.mPlayerPerson;
    if (person)
        person->AttachToHUD(attach);
}

void HUDTarget::AddMenu(cXObject *object, const BString2 &name, u32 icon, ERShader *shader)
{
    if (mHud->mActionMenu) {
        IsMenuAvailable();
        mHud->mActionMenu->AddMenu(object, name, icon, shader);
    }
}

void HUDTarget::AddMenuItem(cXObject *object, Interaction *action, const BString2 &name, u32 icon,
                            ERShader *shader, int a, bool b) const
{
    if (mHud->mActionMenu) {
        IsMenuAvailable();
        mHud->mActionMenu->AddMenuItem(object, action, name, icon, shader, b);
    }
}

void HUDTarget::NotifyMenuRemoveObj(cXObject *object)
{
    ActionMenu *menu = mHud->mActionMenu;
    if (menu && menu->IsObjectInMenu(object))
        mHud->mActionMenu->CloseMenuInline(false);
}

void HUDTarget::NotifyLotEndOccured()
{
    if (mHud)
        mHud->NotifyLotEndOccured();
}

void HUDTarget::NotifyLotStartOccured()
{
    if (mHud)
        mHud->NotifyLotStartOccured();
}

// The Wii's bodies: IsMenuAvailable's answer is not used.
void HUDTarget::CompleteMenu()
{
    if (mHud->mActionMenu) {
        IsMenuAvailable();
        mHud->mActionMenu->CompleteMenu();
    }
}

int HUDTarget::ShowMenu(bool a)
{
    int shown = 0;
    if (mHud->mActionMenu) {
        IsMenuAvailable();
        shown = mHud->mActionMenu->ShowMenu(a);
    }
    return shown;
}

// Quitting a lot: the flow asks for state 1 and the HUD hides for good.
void HUDTarget::GotoMainMenu()
{
    mHudTransitionTarget = 1;
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)1);
}

void HUDTarget::Update()
{
    UpdateTutorialLocksInline();
    if (--mClockTimer == 0) {
        mClockTimer = 30;
        UpdateClock();
    }
}

// Strings that strcpy copies: a literal would be copied inline, and the game calls strcpy.
static const char sZero[] = "0";
static const char sOne[] = "1";
static const char sLoaded[] = "loaded";

void HUDTarget::SetPlayerVariable(const char *name, const char *value)
{
    if (strcmp("HUD_pause", name) == 0) {
        H2DTarget::IncPause(false);
    } else if (strcmp("HUD_state", name) == 0) {
        mHUDHidden = AtoI(value);
        switch ((u32)mHUDHidden) {
        case 0:
            OnHUDHide();
            break;
        case 1:
            OnHUDHideStart();
            break;
        case 2:
            OnHUDShow();
            break;
        }
    } else if (strcmp("HUD_playerState", name) == 0) {
        u32 state = AtoI(value);
        switch (state) {
        case 0:
            OnPlayerHUDHide();
            break;
        case 1:
            OnPlayerHUDHideStart();
            break;
        case 2:
            OnPlayerHUDShow();
            break;
        case 3:
            mPlayerHUDState = state;
            break;
        }
    } else if (strcmp("HUD_hideImmediate", name) == 0) {
        OnHUDHideStart();
        OnPlayerHUDHideStart();
        OnPlayerHUDHide();
        OnHUDHide();
        mHUDHidden = 0;
        mPlayerHUDState = 0;
    } else if (strcmp("HUD_preload_flash", name) == 0) {
    } else if (strcmp("HUD_gotoXAMFailed", name) == 0) {
        mHudTransitionTarget = 0;
    }
}

int HUDTarget::GetPlayerVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strncmp("HUD_tutorial", name, 12) == 0) {
        Sprintf(result, "%d", mTutorialStage);
    } else if (strncmp("HUD_modeless_has_continue", name, 25) == 0) {
        if (mModeless && mModeless->mHasContinue)
            strcpy(result, sOne);
        else
            strcpy(result, sZero);
    } else if (strncmp("HUD_quit_requested", name, 18) == 0) {
        if (mHudTransitionTarget == 1)
            strcpy(result, sOne);
        else
            strcpy(result, sZero);
    } else if (strcmp("HUD_hidden", name) == 0) {
        if (ShouldHUDBeVisible())
            strcpy(result, sZero);
        else
            strcpy(result, sOne);
    } else if (strncmp("HUD_exists", name, 10) == 0) {
        if (!_globals.field_0x484 && !_globals.field_0x47c && !_globals.field_0x480
            && (u32)mHudTransitionTarget < 2)
            strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}

#ifdef NON_MATCHING
// 9 of 123 words differ (aligned), all in the inlined IsTransitionLoad: the game keeps the type
// in $a2 and the result in $v1 and picks 0 or 1 with movn; ours makes the result with
// slti/xori. Tried: a switch on 3 and 4 with and without a default, the same through a second
// inline (Wii's pair), nested ifs, an early return, a conditional, a long and a bool result.
// The modeless dialog's texts, and the lot's name while a lot loads or is open.
int HUDTarget::GetPlayerLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strcmp("HUD_modeless_dialog_title", name) == 0) {
        if (mModeless && mModeless->mTitle.length())
            ewcscpy(text, mModeless->mTitle.c_str());
    } else if (strcmp("HUD_modeless_dialog_text", name) == 0) {
        if (mModeless && mModeless->mText.length())
            ewcscpy(text, mModeless->mText.c_str());
    } else if (strcmp("HUD_modeless_continue_text", name) == 0) {
        if (mModeless && mModeless->mContinue.length())
            ewcscpy(text, mModeless->mContinue.c_str());
    } else if (strcmp("HUD_lot_name", name) == 0) {
        const char *house = 0;
        if (_globals.IsTransitionLoad())
            house = GetHouseNameText(_globals.mTransitionLot);
        else if (_globals.mHouse)
            house = _globals.mHouse->GetHouseName();
        if (house) {
            ELocString loc = _globals.HouseNameText(house);
            const u16 *chars = loc;
            if (chars)
                ewcscpy(text, chars);
        }
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}
#endif

// The action menu's icons. Names ours.
extern const char *sHUDIconNames[5]; // 0x499980

void HUDTarget::InstallHUDIcons()
{
    Install2DObject(sHUDIconNames[0], 0x1b9d263c, 0);
    Install2DObject(sHUDIconNames[1], 0xf0c635f1, 0);
    Install2DObject(sHUDIconNames[2], 0x18a80280, 0);
    Install2DObject(sHUDIconNames[3], 0x514cdf07, 0);
    Install2DObject(sHUDIconNames[4], 0x472475e0, 0);
}

int HUDTarget::ManageHUD(s16 instance, s16 operation, s16 player)
{
    switch (operation) {
    case 0:
        ShowHUDInline();
        break;
    case 1:
        HideHUDInline();
        break;
    case 2:
        RequestHUDInline(0, 0, instance);
        break;
    }
    return 1;
}

static const u16 sPM[] = { 'p', 'm', 0 };
static const u16 sAM[] = { 'a', 'm', 0 };

// Simulator globals 5, 6 and 0 hold the minute, the second and the hour of the day.
void HUDTarget::UpdateClock() const
{
    cSimulator *sim = GetSimulator();
    if (sim) {
        UIDB::UIDBSetInt("mins", sim->GetGlobal(5));
        UIDB::UIDBSetInt("secs", sim->GetGlobal(6));
        u32 hour = sim->GetGlobal(0);
        UIDB::UIDBSetInt("hours24", hour);
        if (hour >= 12)
            UIDB::UIDBSetString("meridian", sPM);
        else
            UIDB::UIDBSetString("meridian", sAM);
        if (hour > 12)
            hour -= 12;
        if (hour == 0)
            hour = 12;
        UIDB::UIDBSetInt("hours", hour);
    }
}

// Wii's body: in a level with the game drawn, no letterboxed or HUD-less camera, none of the
// two global holds, the HUD enabled and no transition pending. IsMenuAvailable inlines it.
inline bool HUDTarget::ShouldHUDBeVisibleInline() const
{
    if (GetSimulator() && _gd.mDrawGameStates && _gd.mInLevel) {
        CameraDirector *director = _globals.mCameraDirector;
        if (director) {
            if (director->IsInControl() && director->GetLetterBox())
                return 0;
            if (director->IsForceDisableHud())
                return 0;
        }
        if (_globals.field_0x484 || _globals.field_0x480 || !mHUDEnabled)
            return 0;
        if (!mHudTransitionTarget)
            return 1;
    }
    return 0;
}

#ifdef NON_MATCHING
// 2 of 54 words differ: the last test loads mHudTransitionTarget into $v1 where the game uses
// $v0 (`lw $v0, 0xc0($s0)`); everything else matches. The logic is proven: this same text, made
// an inline defined after OnPlayerHUDHideStart's call, compiles to the game's bytes, but GCC
// puts that copy in a weak .gnu.linkonce section after Update, not at 0x2E1508 in source order.
// Returning through ShouldHUDBeVisibleInline costs 15 words ($v1 and a move). Tried: the
// Wii's single if-chain (42), early returns (21), and for the last tests ||-chains, a
// local, `== 0`, the accessor, `return !target`, a local copy of the field, and bool or int
// returns, all 2 or more.
bool HUDTarget::ShouldHUDBeVisible() const
{
    if (GetSimulator() && _gd.mDrawGameStates && _gd.mInLevel) {
        CameraDirector *director = _globals.mCameraDirector;
        if (director) {
            if (director->IsInControl() && director->GetLetterBox())
                return 0;
            if (director->IsForceDisableHud())
                return 0;
        }
        if (_globals.field_0x484 || _globals.field_0x480 || !mHUDEnabled)
            return 0;
        if (!mHudTransitionTarget)
            return 1;
    }
    return 0;
}
#endif

#ifdef NON_MATCHING
// 11 of 76 words differ: the inlined ShouldHUDBeVisible builds its result in $v1 and copies it
// to $a2, where the game builds it in $v0 (`move $a2, $v0`); branches and size are right. Tried:
// early returns, `if (...) return ShouldHUDBeVisible();`, an int or bool `available` local
// (both fold the inline's `return 0`s into it and keep it in $s2 over the call), a nested if,
// int and bool returns on both functions, and a separate inline copy of the test.
bool HUDTarget::IsMenuAvailable() const
{
    ActionMenu *menu = mHud->mActionMenu;
    return menu && !(GetTutorialLocks(mTutorialStage) & 2) && menu->IsMenuAvailable()
        && ShouldHUDBeVisibleInline();
}
#endif

HUDTarget::~HUDTarget()
{
    ReleaseControllers();
    if (mCurveTable) {
        delete mCurveTable;
        mCurveTable = 0;
    }
    delete mHud;
    mHud = 0;
    _gd.mHud = 0;
    UIObjectBaseClean();
}

// The curves of the mode's motives, read from the object's resources. 0 without a HUD mode.
int HUDTarget::ApplyMotiveCurveArray(u32 namespaceID, s16 curves)
{
    if (mHUDSubMode == 0)
        return 0;
    if (mCurveTable) {
        delete mCurveTable;
        mCurveTable = 0;
    }
    mCurveTable = new MotiveCurveTable(mHUDSubMode + 2, 8);
    mCurveTable->LoadFromFile(namespaceID, curves);
    return 1;
}

HUDTarget::HUDTarget() : mCurveTable(0)
{
    UI_OBJECT_FUNCTORS(HUDTarget);
    mBankName = "HUDTarget";
    UIObjectBaseInit();
    mClockTimer = 1;
    mHUDMode = 0;
    mHUDSubMode = 0;
    field_0xa0 = 0;
    field_0x94 = 0.0f;
    mModeless = 0;
    field_0x9c = 0;
    field_0xa4 = 0;
    field_0xa8 = 0;
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallHUDIcons();
    mButtonFilter = 0;
    AttachControllers();
    if (_fontman.IsValid(_globals.GetGameFontID()))
        m_pFont = _fontman.AddRef(_globals.GetGameFontID(), 0, 0);
    mHUDEnabled = 0;
    mHUDHidden = 0;
    mPlayerHUDState = 0;
    mTutorialStage = 0;
    UpdateClock();
    mHudTransitionTarget = 0;
    mHUDParam = 0;
    mHud = new H2DTarget;
    _gd.mHud = mHud;
    mHUDEnabled = 1;
    mHudTransitionTarget = 0;
    UpdateActivePlayer(true);
}
