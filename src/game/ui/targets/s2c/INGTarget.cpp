#include "game/ui/targets/s2c/INGTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"

// The Wii's version also moves the pointer cursor; PS2 has no pointer.
// Wii skips the cursor call when a _globals byte (+0x3B7) is set, calls DelVisibilityRef and
// turns off the Apt viewer's analog navigation; PS2 does neither.
INGTarget::~INGTarget()
{
    UIObjectBaseClean();
    if (!mLoadScreens) {
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4d);
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x47);
    }
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "INGTarget::~INGTarget");
    UIObjectBase::popAptButtonFilter(mFilter);
    SetRefrigeratorLevel(0);
}

void INGTarget::Update()
{
    if (mLoadScreens && !_globals.mScreenManager->IsScreenManaged((UIScreenID)0x47)) {
        _globals.mScreenManager->LoadUIScreen((UIScreenID)0x47);
        _globals.mScreenManager->LoadUIScreen((UIScreenID)0x4d);
        mLoadScreens = false;
    }
    if (!mDialogEnded && mDialogTimer > 0.0f) {
        mDialogTimer -= _dt;
        if (mDialogTimer <= 0.0f) {
            mDialogEnded = true;
            EndDialog(false);
        }
    }
}
