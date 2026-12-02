#include "game/ui/targets/s2c/K2YTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIRouter.h"

void K2YTarget::InvokeRouterAcceptCommand()
{
    if (mCommand != 0) {
        mWaiting = false;
        _globals.mRouter->SetVariable(mCommand, "next");
    }
}

void K2YTarget::InvokeRouterCancelCommand()
{
    if (mCommand != 0) {
        mWaiting = false;
        _globals.mRouter->SetVariable(mCommand, "prev");
    }
}
