#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/AptParagraph.h"
#include "common/EGlobal.h"
#include "game/simulator/core/UIDialog.h"
#include "game/GameData.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/core/UIQDTarget.h"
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
    return field_0xa8 != 0;
}

// True while the dialog is still on its way out: anything from spawned to unloading, or while
// field_0xa0 holds it. A dialog still showing is hidden here first.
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
    if (field_0xa0)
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
