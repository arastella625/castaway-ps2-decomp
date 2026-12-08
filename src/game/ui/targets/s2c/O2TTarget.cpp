#include "game/ui/targets/s2c/O2TTarget.h"
#include "common/EGlobal.h"
#include "game/simulator/core/UIDialogInline.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"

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
