#include "game/ui/targets/s2c/INGTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"

// The Wii's version also moves the pointer cursor; PS2 has no pointer.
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
