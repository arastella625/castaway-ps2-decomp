#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/AptParagraph.h"
#include "common/EGlobal.h"
#include "game/simulator/core/UIDialog.h"
#include "game/GameData.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/UIDB.h"
#include "game/interactor/Interactor.h"
#include "game/interactor/InteractorManager.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"

void G2DDummyPrintf(const char *format, ...)
{
}

// While the dialog is up it holds the button filters and its screen (0x36).
G2DTarget::~G2DTarget()
{
    m_bInitComplete = false;
    if (mActive) {
        PopAptButtonFilters();
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x36);
        _gd.mG2DShown = false;
    }
    UIObjectBaseClean();
}

// Tells Flash which button is selected, only for the buttons whose state changed.
void G2DTarget::ReflowButtonSelection()
{
    mReflow.OpenReflowBlock();
    bool selected[3];
    for (int i = 0; i < 3; i++)
        selected[i] = mSelection == i;
    for (int i = 0; i < 3; i++) {
        if (mButtonSelected[i] != selected[i]) {
            mButtonSelected[i] = selected[i];
            mReflow.Reflow_Id(G2D_buttonN_Table[i]);
            mReflow.Reflow_Action(selected[i] ? "Select" : "Unselect");
        }
    }
    mReflow.SubmitReflowBlock();
}

void G2DTarget::HideDialog()
{
    HideDialogInline();
}

void G2DTarget::HideDialogRunCallbacks()
{
    HideDialogRunCallbacksInline();
}

bool G2DTarget::IsG2DActive() const
{
    return IsG2DActiveInline();
}

bool G2DTarget::IsG2DSpawned() const
{
    return IsG2DSpawnedInline();
}

// From state 5 to 6. Wii skips the cursor call when a _globals byte (+0x3B7) is set and calls
// DelVisibilityRef; PS2 has no test and calls the function at 0x2803B0.
void G2DTarget::UnloadUI()
{
    if (mState != 5)
        return;
    mState = 6;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x36);
    _gd.mG2DShown = false;
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "G2DTarget::UnloadUI");
}

void G2DTarget::PushAptButtonFilters()
{
    PushAptButtonFiltersForPlayer();
}

void G2DTarget::ExecuteSelectionCallback(int selection)
{
    if (mSelectionCallback) {
        CBFunctor1<int> *callback = mSelectionCallback;
        mSelectionCallback = 0;
        (*callback)(selection);
    }
}

void G2DTarget::ExecuteZeroInputCallback()
{
    if (mZeroInputCallback) {
        CBFunctor0 *callback = mZeroInputCallback;
        mZeroInputCallback = 0;
        (*callback)();
    }
}

void G2DTarget::ExecuteDialogClosedCallback()
{
    if (mDialogClosedCallback) {
        if (field_0xc8) {
            G2DDummyPrintf("G2DTarget::ExecuteDialogClosedCallback - executing callback\n");
            CBFunctor0 *callback = mDialogClosedCallback;
            mDialogClosedCallback = 0;
            (*callback)();
        } else {
            G2DDummyPrintf("G2DTarget::ExecuteDialogClosedCallback - ignored, DialogClosedCallback "
                           "is disabled\n");
            mDialogClosedCallback = 0;
        }
    } else {
        G2DDummyPrintf("G2DTarget::ExecuteDialogClosedCallback - ignored, DialogClosedCallback is "
                       "null (taken/inactive)\n");
    }
}

bool G2DTarget::CheckPlayerInput(const char *name) const
{
    return mNumButtons != 0;
}

// True while the dialog is still on its way out: anything from spawned to unloading, or while
// mPendingDialog holds it. A dialog still showing is hidden here first.
bool G2DTarget::ServiceG2DShutdown()
{
    bool busy = false;
    switch (mState) {
    case 0:
        busy = false;
        break;
    case 3:
        HideDialogRunCallbacksInline();
        busy = true;
        break;
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
        busy = true;
        break;
    }
    if (mPendingDialog)
        busy = true;
    return busy;
}

// UIDialog's own two functions sit here in the game, between its destructor and the s2c code
// after it: the s2c unity compiled them, with G2DTarget::HideDialog inline.
void UIDialog::SpawnDialog()
{
    _globals.mG2D->SpawnDialog(this);
}

void UIDialog::HideDialog()
{
    field_0x2c.erase(0, (u32)-1);
    field_0x34.erase(0, (u32)-1);
    field_0x38.erase(0, (u32)-1);
    field_0x3c.erase(0, (u32)-1);
    _globals.mG2D->HideDialogInline();
}

static const char sLoaded[] = "loaded";

// Flash asks for the box's size; the first answer marks the dialog active.
int G2DTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x80);
    result[0] = 0;
    if (strcmp("G2D_exists", name) == 0) {
        strcpy(result, sLoaded);
        mActive = true;
    } else if (strcmp("G2D_swf_Type", name) == 0) {
        Sprintf(result, "%d", 2);
    } else if (strcmp("G2D_swf_boxWidth", name) == 0) {
        Sprintf(result, "%d", 0x168);
    } else if (strcmp("G2D_swf_boxHeight1", name) == 0) {
        Sprintf(result, "%d", mBoxHeight1 + 0x28);
    } else if (strcmp("G2D_swf_boxHeight2", name) == 0) {
        Sprintf(result, "%d", (int)mBoxHeight2);
    } else if (strcmp("G2D_swf_boxHeight3", name) == 0) {
        Sprintf(result, "%d", mBoxHeight3);
    } else {
        G2DDummyPrintf("G2DTarget::GetVariable - {%s} not found\n", name);
    }
    strlen(result);
    return (int)result;
}

// G2D_sel<n> is button n's label; a number out of range gets button 0's. The message names
// GetVariable, as the Wii's does.
int G2DTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strncmp("G2D_sel", name, 7) == 0) {
        int n = AtoI(name + 7);
        if (n < 0 || n >= 3)
            G2DDummyPrintf("G2DTarget::GetVariable - BAD Selection number {%s}\n", name);
        switch (n) {
        case 0:
        default:
            ewcscpy(text, field_0x124.c_str());
            break;
        case 1:
            ewcscpy(text, field_0x128.c_str());
            break;
        case 2:
            ewcscpy(text, field_0x12c.c_str());
            break;
        }
    } else if (strcmp("G2D_body_text", name) == 0) {
        ewcscpy(text, field_0x11c.c_str());
    } else if (strcmp("G2D_body2_text", name) == 0) {
        ewcscpy(text, field_0x194.c_str());
    } else if (strcmp("G2D_title_text", name) == 0) {
        ewcscpy(text, field_0x120.c_str());
    } else {
        G2DDummyPrintf("G2DTarget::GetLocalizable - {%s} not found\n", name);
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

void G2DTarget::PushAptButtonFiltersForPlayer()
{
    mFilter = UIObjectBase::pushAptButtonFilterALL(mBankName);
}

void G2DTarget::PopAptButtonFilters()
{
    if (mFilter != (u32)-1) {
        if (mFilter)
            _globals.mAptViewer->PopAptButtonFilter(mFilter);
    }
    mFilter = (u32)-1;
}

EVec2 G2DTarget::GetOptionTextSize(u16 *text, f32 fontSize, EVec2 origin, EVec2 bounds)
{
    MEASURE_TEXT(text, origin, bounds, fontSize)
}

// Wii's name: milliseconds, for a dialog whose own limit is -1.
extern u32 g_g2dDialogTimeout; // 0x4997DC

void G2DTarget::Update()
{
    if (!field_0x90)
        return;
    if (mState == 6) {
        if (!_globals.mScreenManager->IsUIScreenUnloaded((UIScreenID)0x36))
            return;
        UnloadDialog();
        if (mNumButtons > 0) {
            ExecuteSelectionCallback(mSelection);
            if ((u32)mPlayerNumber < 2) {
                UIDB::UIDBSetInt("PlayerNumber", mPlayerNumber);
                mPlayerNumber = -1;
            }
        }
        if (mPendingDialog) {
            SpawnDialog(mPendingDialog);
            UIReflow reflow;
            reflow.ResetSwfAnimation("G2D_swf", "a0");
            mPendingDialog = 0;
        } else {
            ExecuteDialogClosedCallback();
        }
    } else if (mState == 4) {
        if (mNumButtons == 0 && mFrames < 45) {
            mFrames++;
        } else {
            mState = 5;
            field_0x94 = true;
            mReflow.OpenTweenBlock("G2D", 0x7d, 0, "G2D_hide_callback");
            mReflow.Tween_Alpha(0);
            mReflow.SubmitTweenBlock();
        }
    } else if (mState == 3) {
        if (mPendingDialog && mPendingDialog->field_0x2c.length() == 0) {
            HideDialog();
        } else if (mPendingDialog) {
            SetupDialogData(mPendingDialog);
            CalculateBackgroundSize();
            SetupWidgets();
            mReflow.ResetSwfAnimation("G2D_swf", "a0");
            mPendingDialog = 0;
        } else {
            if (!field_0x9c) {
                if (++mFrames > 45)
                    field_0x9c = true;
            }
            if (mNumButtons > 0 && (_globals.mEnableModalDialogTimeout || field_0xbc) && !mTimedOut &&
                mTimeLeft > 0.0f) {
                mTimeLeft -= _dt;
                if (mTimeLeft <= 0.0f) {
                    mSelection = 3;
                    mTimedOut = true;
                    HideDialogRunCallbacks();
                }
            }
        }
    }
}

// Shows a dialog, or keeps it for later when another one is up and differs from it.
void G2DTarget::SpawnDialog(UIDialog *dialog)
{
    if (dialog && dialog->field_0x2c.length() == 0)
        return;
    if (mState != 0) {
        if (field_0x11c.compare(dialog->field_0x2c, 0, (u32)-1) ||
            field_0x124.compare(dialog->field_0x34, 0, (u32)-1) ||
            field_0x128.compare(dialog->field_0x38, 0, (u32)-1) ||
            field_0x12c.compare(dialog->field_0x3c, 0, (u32)-1) ||
            mSelectionCallback != &dialog->mSelectionFunctor ||
            mZeroInputCallback != &dialog->mZeroInputFunctor ||
            mDialogClosedCallback != &dialog->mClosedFunctor || mFirstSelection != dialog->field_0x4 ||
            mNumButtons != dialog->mNumButtons)
            mPendingDialog = dialog;
        return;
    }
    for (int i = 0; i < 3; i++) {
        mButtonSelected[i] = 2;
        field_0x178[i] = 2;
        field_0x184[i] = 2;
    }
    mPendingDialog = 0;
    mSelection = dialog->field_0x4;
    mSelectionCallback = 0;
    mZeroInputCallback = 0;
    H2DTarget::IncPause(false);
    InteractorModule::InteractorManager *manager = InteractorModule::InteractorManager::GetSingleton();
    if (manager && manager->IsInitialized()) {
        InteractorModule::Interactor *interactor = manager->GetPlayerInteractor(0, -1);
        if (interactor)
            interactor->ResetInputState();
    }
    SetupDialogData(dialog);
    if (_globals.mEnableModalDialogTimeout)
        mTimeLimit = mTimeLeft = 0.5f;
    else if (dialog->field_0x18 == -1)
        mTimeLimit = mTimeLeft = g_g2dDialogTimeout * 0.001f;
    else
        mTimeLimit = mTimeLeft = dialog->field_0x18 * 0.001f;
    // Wii: UIObjectBase::InstallUpdate, inlined on PS2.
    if (mEnabled && mUpdateFunctor)
        mUpdateTable->InstallEntry((UIUpdateTable::UpdateTablePriority)0x4b, mUpdateFunctor, mBankName);
    SetShaders(dialog);
    CalculateBackgroundSize();
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x36);
    _gd.mG2DShown = true;
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "G2DTarget::SpawnDialog");
    UIAUDIO::Instance()->PlaySound(0xAE80F928);
    mSpawned = true;
    mState = 1;
}

// The widest of the three buttons' texts with 64 to spare, from 96 to 320.
f32 G2DTarget::CalculateMaxOptionWidth()
{
    f32 widest = 32.0f;
    EVec2 size(0.0f);
    EVec2 origin(0.0f, 0.0f);
    EVec2 bounds(640.0f, 488.0f);
    size = GetOptionTextSize((u16 *)field_0x124.c_str(), 12.0f, origin, bounds);
    if (size.x > widest)
        widest = size.x;
    size = GetOptionTextSize((u16 *)field_0x128.c_str(), 12.0f, origin, bounds);
    if (size.x > widest)
        widest = size.x;
    size = GetOptionTextSize((u16 *)field_0x12c.c_str(), 12.0f, origin, bounds);
    if (size.x > widest)
        widest = size.x;
    widest += 64.0f;
    if (widest > 320.0f)
        widest = 320.0f;
    return widest;
}

static const u16 sDefaultText[] = { 'D', 'e', 'f', 'a', 'u', 'l', 't', ' ', 'T', 'e', 'x', 't', 0 };
static const u16 sNoText[] = { 0 };

G2DTarget::G2DTarget()
    : mActive(false), field_0x90(false), field_0x94(false), mFrames(0), field_0x9c(false), mSelection(0),
      field_0xd0(0), field_0xd4(0), field_0xd8(0), field_0xdc(0), field_0xde(0), mPlayerNumber(-1), mState(0)
{
    UI_OBJECT_FUNCTORS(G2DTarget);
    mBankName = "G2DTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("G2D_exists");
    InstallGetVariableCommand("G2D_swf_boxWidth");
    InstallGetVariableCommand("G2D_swf_Type");
    InstallGetVariableCommand("G2D_swf_boxHeight1");
    InstallGetVariableCommand("G2D_swf_boxHeight2");
    InstallGetVariableCommand("G2D_swf_boxHeight3");
    InstallSetVariableCommand("G2D_ready");
    InstallSetVariableCommand("G2D_show_callback");
    InstallSetVariableCommand("G2D_hide_callback");
    InstallSetVariableCommand("G2D_DPAD_UP");
    InstallSetVariableCommand("G2D_DPAD_DOWN");
    InstallSetVariableCommand("G2D_X_BUTTON");
    InstallSetVariableCommand("G2D_SELECT_BUTTON");
    InstallSetVariableCommand("G2D_CANCEL_BUTTON");
    InstallSetVariableCommand("G2D_loaded");
    InstallGetLocalizableCommand("G2D_title_text");
    InstallGetLocalizableCommand("G2D_body_text");
    InstallGetLocalizableCommand("G2D_body2_text");
    InstallGetLocalizableCommand("G2D_sel0");
    InstallGetLocalizableCommand("G2D_sel1");
    InstallGetLocalizableCommand("G2D_sel2");
    Install2DObject("G2D_icon", 0x9F93FF74, 0);
    Install2DObject("G2D_icon_background", 0x9F93FF74, 0);
    field_0xa4 = 0;
    field_0xb0 = 0;
    mNumButtons = 1;
    field_0xb8 = 0;
    field_0xbc = true;
    field_0xc4 = 1;
    field_0xc8 = false;
    mTimedOut = false;
    field_0xcc = 0;
    mPendingDialog = 0;
    mBoxHeight1 = 0;
    mSpawned = false;
    mState = 0;
    field_0x11c.assign(sDefaultText);
    field_0x194.assign(sNoText);
    field_0x120 = field_0x11c;
    field_0x124 = field_0x11c;
    field_0x128 = field_0x11c;
    field_0x12c = field_0x11c;
    mTimeLeft = 0.0f;
    mFilter = (u32)-1;
    m_bInitComplete = true;
}
