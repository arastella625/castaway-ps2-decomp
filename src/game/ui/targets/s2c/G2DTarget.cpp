#include "game/ui/targets/s2c/G2DTarget.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"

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
    if (mState != 3) {
        G2DDummyPrintf("G2DTarget::HideDialog - can only hide when dialog is visible");
        return;
    }
    if (!field_0xc8)
        mDialogClosedCallback = 0;
    mSelectionCallback = 0;
    mZeroInputCallback = 0;
    mState = 4;
}

void G2DTarget::HideDialogRunCallbacks()
{
    if (mState != 3) {
        G2DDummyPrintf("G2DTarget::HideDialogRunCallbacks - can only hide when dialog is not visible");
        return;
    }
    mState = 4;
}

bool G2DTarget::IsG2DActive() const
{
    return mActive;
}

bool G2DTarget::IsG2DSpawned() const
{
    return mSpawned;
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
