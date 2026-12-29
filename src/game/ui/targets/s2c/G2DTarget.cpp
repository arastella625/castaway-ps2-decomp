#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/AptParagraph.h"
#include "engine/graphics/ERShader.h"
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
inline void G2DTarget::ReflowButtonSelectionInline()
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

void G2DTarget::ReflowButtonSelection()
{
    ReflowButtonSelectionInline();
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
        Sprintf(result, "%d", (int)mTitleSize.y);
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
      mPicture(0), mIcon(0), mIconBackground(0),
      mPictureHeight(0), mPictureWidth(0), mPlayerNumber(-1), mState(0)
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

// The buttons act only while the dialog shows (state 3), for its own player. The dialog fades
// in on G2D_loaded, and G2D_show_callback says it is up.
void G2DTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("G2D_X_BUTTON", name) == 0) {
        if (!CheckPlayerInput(value))
            return;
        if (mState != 3)
            return;
        UIAUDIO::Instance()->PlaySound(0xCF99DB1E);
        HideDialogRunCallbacks();
    } else if (strcmp("G2D_SELECT_BUTTON", name) == 0) {
        if (!CheckPlayerInput(value))
            return;
        if (mState != 3)
            return;
        if (!field_0xcc)
            return;
        UIAUDIO::Instance()->PlaySound(0xCF99DB1E);
        HideDialogRunCallbacks();
    } else if (strcmp("G2D_CANCEL_BUTTON", name) == 0) {
        if (!CheckPlayerInput(value))
            return;
        if (mState != 3)
            return;
        if (!field_0xc4)
            return;
        mSelection = 3;
        UIAUDIO::Instance()->PlaySound(0x2AAFF358);
        HideDialogRunCallbacks();
    } else if (strcmp("G2D_DPAD_UP", name) == 0) {
        if (!CheckPlayerInput(value))
            return;
        if (mState == 3) {
            int old = mSelection;
            mTimeLeft = mTimeLimit;
            mSelection--;
            if (mSelection == -1)
                mSelection = mNumButtons - 1;
            else
                mSelection = mSelection % mNumButtons;
            if (old != mSelection) {
                ReflowButtonSelection();
                UIAUDIO::Instance()->PlaySound(0x64AC15);
            }
        }
    } else if (strcmp("G2D_DPAD_DOWN", name) == 0) {
        if (!CheckPlayerInput(value))
            return;
        if (mState != 3)
            return;
        int old = mSelection;
        mTimeLeft = mTimeLimit;
        mSelection++;
        mSelection = mSelection % mNumButtons;
        if (old != mSelection) {
            ReflowButtonSelection();
            UIAUDIO::Instance()->PlaySound(0x64AC15);
        }
    } else if (strcmp("G2D_loaded", name) == 0) {
        field_0x90 = true;
        PushAptButtonFilters();
        mAnalogNavigation = UIDB::UIDBGetInt("DisableAnalogNavigation");
        UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
        SetupWidgets();
        mReflow.OpenReflowBlock();
        mReflow.Reflow_Id("G2D");
        mReflow.Reflow_Visibility(true);
        mReflow.Reflow_Alpha(0);
        mReflow.SubmitReflowBlock();
        mReflow.OpenTweenBlock("G2D", 0xaf, 0, "G2D_show_callback");
        mReflow.Tween_Alpha(0xff);
        mReflow.SubmitTweenBlock();
        field_0x94 = true;
        mState = 2;
    } else if (strcmp("G2D_ready", name) == 0) {
    } else if (strcmp("G2D_show_callback", name) == 0) {
        mState = 3;
        if (mNumButtons == 0)
            ExecuteZeroInputCallback();
    } else if (strcmp("G2D_hide_callback", name) == 0) {
        field_0x94 = false;
        UnloadUI();
    }
}

// Once the fade out is over: gives back the button filters, the analogue navigation setting and
// the pause, and empties the texts.
void G2DTarget::UnloadDialog()
{
    if (mState != 6)
        return;
    mState = 0;
    if (!field_0xc8)
        mDialogClosedCallback = 0;
    mSpawned = false;
    mActive = false;
    UIDB::UIDBSetInt("DisableAnalogNavigation", mAnalogNavigation);
    if (mFilter != (u32)-1) {
        if (mFilter)
            _globals.mAptViewer->PopAptButtonFilter(mFilter);
    }
    mFilter = (u32)-1;
    field_0x11c.erase(0, (u32)-1);
    field_0x194.erase(0, (u32)-1);
    field_0x120.erase(0, (u32)-1);
    field_0x124.erase(0, (u32)-1);
    field_0x128.erase(0, (u32)-1);
    field_0x12c.erase(0, (u32)-1);
    Install2DObject("G2D_icon", 0x9F93FF74, 0);
    Install2DObject("G2D_icon_background", 0x9F93FF74, 0);
    if (mEnabled && mUpdateFunctor)
        mUpdateTable->UnInstallEntry(mUpdateFunctor);
    H2DTarget::ReleasePause(false);
}

// Each of the three pictures is a shader the dialog holds, a shader's id, or an empty one; a
// dialog with a title gets a default icon.
void G2DTarget::SetShaders(UIDialog *dialog)
{
    if (!dialog)
        return;
    s16 height = dialog->field_0x58;
    s16 width = dialog->field_0x5a;
    if (dialog->field_0x50 && dialog->field_0x50->GetShader()) {
        mPictureHeight = height;
        mPictureWidth = width;
        Install2DObject("G2D_picture", dialog->field_0x50, 0);
    } else if (dialog->field_0x54) {
        Install2DObject("G2D_picture", dialog->field_0x54, 0);
    } else {
        Install2DObject("G2D_picture", 0x9F93FF74, 0);
    }
    if (dialog->field_0x40 && dialog->field_0x40->GetShader())
        Install2DObject("G2D_icon", dialog->field_0x40, 0);
    else if (dialog->field_0x44)
        Install2DObject("G2D_icon", dialog->field_0x44, 0);
    else if (field_0x120.length())
        Install2DObject("G2D_icon", 0xD2205195, 0);
    else
        Install2DObject("G2D_icon", 0x9F93FF74, 0);
    if (dialog->field_0x48 && dialog->field_0x48->GetShader())
        Install2DObject("G2D_icon_background", dialog->field_0x48, 0);
    else if (dialog->field_0x4c)
        Install2DObject("G2D_icon_background", dialog->field_0x4c, 0);
    else
        Install2DObject("G2D_icon_background", 0x9F93FF74, 0);
}

// Takes the dialog's settings and texts over, with a message for each that makes no sense.
void G2DTarget::SetupDialogData(UIDialog *dialog)
{
    field_0xa4 = dialog->field_0x8;
    if (field_0xa4 < 0 || field_0xa4 > 3)
        G2DDummyPrintf("G2DTarget::SetupDialogData - bad mode {%d}\n", field_0xa4);
    mNumButtons = dialog->mNumButtons;
    if (mNumButtons < 0 || mNumButtons > 3)
        G2DDummyPrintf("G2DTarget::SetupDialogData - invalid number_of_selections {%d}\n", mNumButtons);
    field_0xb0 = dialog->field_0xc;
    if (mNumButtons == 0 && field_0xb0 != 1) {
        G2DDummyPrintf("G2DTarget::SetupDialogData - No input dialog w/continueType {%d} is INCORRECT\n",
                       field_0xb0);
        field_0xb0 = 1;
    }
    mFirstSelection = dialog->field_0x4;
    if (mNumButtons != 0 && mFirstSelection >= mNumButtons)
        G2DDummyPrintf("G2DTarget::SetupDialogData - preselected value {%d} out of range for {%d} items\n",
                       mFirstSelection, mNumButtons);
    if (field_0xb0 < 0 || field_0xb0 > 3)
        G2DDummyPrintf("G2DTarget::SetupDialogData - invalid continue type {%d}\n", field_0xb0);
    field_0xb8 = dialog->field_0x10 != 0;
    field_0xbc = dialog->field_0x14 != 0;
    mTimedOut = false;
    field_0xc4 = dialog->field_0x1c != 0;
    field_0xc8 = dialog->field_0x20 != 0;
    field_0xcc = dialog->field_0x24 != 0;
    if (dialog->field_0x2c.length() == 0) {
        field_0x11c = (const u16 *)"\0";
        field_0x194 = (const u16 *)"\0";
    } else {
        field_0x11c = dialog->field_0x2c;
        field_0x194 = (const u16 *)"\0";
    }
    field_0x120 = dialog->field_0x30;
    field_0x124 = dialog->field_0x34;
    if (field_0x124.length() == 0 && mNumButtons > 0)
        G2DDummyPrintf("G2DTarget::SetupDialogData - selection 0 required, but no text provided\n");
    field_0x128 = dialog->field_0x38;
    if (field_0x128.length() == 0 && mNumButtons > 1)
        G2DDummyPrintf("G2DTarget::SetupDialogData - selection 1 required, but no text provided\n");
    field_0x12c = dialog->field_0x3c;
    if (field_0x12c.length() == 0 && mNumButtons > 2)
        G2DDummyPrintf("G2DTarget::SetupDialogData - selection 2 required, but no text provided\n");
    mPicture = dialog->field_0x50;
    mPictureHeight = 0;
    mPictureWidth = 0;
    if (mPicture) {
        mPictureWidth = dialog->field_0x5a;
        mPictureHeight = dialog->field_0x58;
        Install2DObject("G2D_picture", mPicture, 0);
    }
    mIcon = dialog->field_0x40;
    if (mIcon)
        Install2DObject("G2D_icon", mIcon, 0);
    mIconBackground = dialog->field_0x48;
    if (mIconBackground)
        Install2DObject("G2D_icon_background", mIconBackground, 0);
    // The Wii build calls the three tests and drops the answers; on PS2 they leave no code, only
    // the order of the addresses below.
    (int)dialog->mSelectionFunctor;
    (int)dialog->mZeroInputFunctor;
    (int)dialog->mClosedFunctor;
    mSelectionCallback = &dialog->mSelectionFunctor;
    mZeroInputCallback = &dialog->mZeroInputFunctor;
    mDialogClosedCallback = &dialog->mClosedFunctor;
}

// The box is as high as its title, its body and its buttons need. The body goes to the right of
// the picture; what is longer than the picture goes on below it, as a second text.
void G2DTarget::CalculateBackgroundSize()
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    ewcscpy(text, field_0x11c.c_str());
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    field_0x11c.assign(text);
    SimsAptFreeFunc(text);
    EVec2 origin(0.0f, 0.0f);
    mBoxSize = EVec2(320.0f, 224.0f);
    mBodySize = EVec2(280.0f, 200.0f);
    mBody2Size = mBodySize;
    mTitleSize = EVec2(256.0f, 200.0f);
    mOptionWidth = CalculateMaxOptionWidth();
    mBodyPosition = EVec2(mBoxSize.x - mBodySize.x * 0.5f, mBoxSize.y - mBodySize.y * 0.5f);
    mBody2Position = mBodyPosition;
    field_0x114 = EVec2(mBodyPosition.x - 32.0f, mBodyPosition.y + 32.0f);
    mPictureSize = EVec2(0.0f, 0.0f);
    f32 height;
    if (mPicture) {
        mPictureSize.x = mPictureWidth;
        mPictureSize.y = mPictureHeight;
        mBodySize.x -= mPictureSize.x + 8.0f;
        EVec2 size = GetOptionTextSize((u16 *)field_0x11c.c_str(), 12.0f, origin, mBodySize);
        if (size.y <= mPictureSize.y) {
            height = mPictureSize.y;
        } else {
            CalculateBody1AndBody2();
            EVec2 first = GetOptionTextSize((u16 *)field_0x11c.c_str(), 12.0f, origin, mBodySize);
            EVec2 second = GetOptionTextSize((u16 *)field_0x194.c_str(), 12.0f, origin, mBody2Size);
            mBodyHeight = first.y + 1.0f;
            mBody2Position.y = mBodyPosition.y + mBodyHeight;
            height = mBodyHeight + second.y;
        }
    } else {
        EVec2 size = GetOptionTextSize((u16 *)field_0x11c.c_str(), 12.0f, origin, mBodySize);
        height = size.y;
    }
    mBodySize.y = height;
    if (field_0x120.length()) {
        EVec2 size = GetOptionTextSize((u16 *)field_0x120.c_str(), 14.0f, origin, mTitleSize);
        mTitleSize.y = (int)(size.y + 24.0f);
        f32 title = (int)(mTitleSize.y + 4.0f);
        height += title;
        mBodyPosition.y += title;
    } else {
        mTitleSize.x = mTitleSize.y = 0.0f;
    }
    if (mNumButtons > 0)
        height += mNumButtons * 30.0f + 22.0f;
    mBoxHeight1 = (u32)(height + 24.0f);
    mBoxHeight3 = (int)(mBodySize.y + 24.0f);
}

// Places everything in the movie as CalculateBackgroundSize laid it out.
void G2DTarget::SetupWidgets()
{
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("G2D_swf_container");
    mReflow.Reflow_X(0x8c);
    mReflow.Reflow_Y(0xe0 - ((mBoxHeight1 + 0x28) >> 1));
    for (int i = 0; i < 3; i++) {
        mReflow.Reflow_Id(G2D_buttonN_Table[i]);
        if (i < mNumButtons)
            mReflow.Reflow_Visibility(true);
        else
            mReflow.Reflow_Visibility(false);
    }
    f32 y = (0xe0 - (mBoxHeight1 >> 1)) + 12.0f;
    mReflow.Reflow_Id("G2D_title");
    mReflow.Reflow_X((u32)mBodyPosition.x + 0x20);
    mReflow.Reflow_Y((u32)y);
    mReflow.Reflow_W((u32)mTitleSize.x);
    if (field_0x120.length())
        mBodyPosition.y = y + mTitleSize.y + 4.0f;
    else
        mBodyPosition.y = y;
    mReflow.Reflow_Id("G2D_picture");
    mReflow.Reflow_X((u32)(mBodyPosition.x + mPictureSize.x * 0.5f));
    mReflow.Reflow_Y((u32)(mBodyPosition.y + mPictureSize.y * 0.5f));
    mReflow.Reflow_W((u32)mPictureSize.x);
    mReflow.Reflow_H((u32)mPictureSize.y);
    mReflow.Reflow_Id("G2D_icon");
    mReflow.Reflow_X((u32)(mBodyPosition.x - 4.0f));
    mReflow.Reflow_Y((u32)(y + 8.0f));
    mReflow.Reflow_Id("G2D_icon_background");
    mReflow.Reflow_X((u32)mBodyPosition.x);
    mReflow.Reflow_Y((u32)(y + 16.0f));
    if (mPictureSize.x > 0.0f) {
        mBody2Position.y = mBodyPosition.y + mBodyHeight;
        mReflow.Reflow_Id("G2D_body2");
        mReflow.Reflow_X((u32)mBody2Position.x);
        mReflow.Reflow_Y((u32)mBody2Position.y);
        mReflow.Reflow_W((u32)mBody2Size.x);
    }
    mReflow.Reflow_Id("G2D_body");
    if (mPictureSize.x > 0.0f)
        mReflow.Reflow_X((u32)(mBodyPosition.x + mPictureSize.x + 8.0f));
    else
        mReflow.Reflow_X((u32)mBodyPosition.x);
    mReflow.Reflow_Y((u32)mBodyPosition.y);
    mReflow.Reflow_W((u32)mBodySize.x);
    if (mNumButtons > 0) {
        f32 bottom;
        if (mPictureSize.y > mBodySize.y)
            bottom = mBodyPosition.y + mPictureSize.y + 16.0f;
        else
            bottom = mBodyPosition.y + mBodySize.y + 16.0f;
        mReflow.Reflow_Id("G2D_options");
        mReflow.Reflow_X((u32)(mBoxSize.x - 160.0f - 32.0f + 28.0f));
        mReflow.Reflow_Y((u32)bottom);
        for (int i = 0; i < 3; i++) {
            mReflow.Reflow_Id(G2D_buttonN_Table[i]);
            if (mSelection == i && i < mNumButtons)
                mReflow.Reflow_Action("Select");
            else
                mReflow.Reflow_Action("Unselect");
        }
        for (int i = 0; i < mNumButtons; i++) {
            mReflow.Reflow_Id(G2D_buttonN_Table[i]);
            mReflow.Reflow_W((u32)mOptionWidth);
            mReflow.Reflow_X(0xa4 - (int)mOptionWidth / 2);
        }
    }
    mReflow.SubmitReflowBlock();
    ReflowButtonSelectionInline();
}

// Wii's name, out of line there (game/misc).
inline bool IsSpaceW(u16 c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

// Finds how much of the body fits beside the picture: adds a word at a time, and once the text
// is as high as the picture, stops at the word that starts another line. The text up to the
// word before stays in field_0x11c, and the rest goes to field_0x194.
void G2DTarget::CalculateBody1AndBody2()
{
    EVec2 position(0.0f, 0.0f);
    EVec4 colour(1.0f, 1.0f, 1.0f, 1.0f);
    AptParagraph paragraph;
    BString2 first[2];
    BString2 second[2];
    int current = 0;
    int last = 1;
    int lines = -1;
    int length = field_0x11c.length();
    int start = 0;
    while (start < length) {
        BString2 &body = first[current];
        BString2 &rest = second[current];
        body = first[last];
        int end = start;
        while (end < length && !IsSpaceW(field_0x11c[end]))
            end++;
        int count = end - start + 1;
        BString2 word(field_0x11c.c_str() + start, count);
        body += word;
        start += count;
        rest = BString2(field_0x11c.c_str() + start);
        paragraph.Build(position, mBodySize, 12.0f, colour, AptParagraph::kAlignment0,
                        (u16 *)body.c_str());
        if (paragraph.GetParagraphHeight() >= mPictureSize.y) {
            if (lines == -1) {
                lines = paragraph.mCount;
            } else if ((int)paragraph.mCount > lines) {
                field_0x11c = first[last];
                field_0x194 = second[last];
                return;
            }
        }
        last = current;
        current = 1 - current;
    }
}
