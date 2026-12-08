#include "game/ui/targets/s2c/M2MTarget.h"
#include "common/EGlobal.h"
#include "game/simulator/core/UIDialogInline.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"

// PS2 calls AddVisibilityRef where Wii calls it too, first thing.
M2MTarget::~M2MTarget()
{
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "M2MTarget::~M2MTarget");
    if (field_0x1a0 != 5)
        UnloadDialog();
    UIObjectBaseClean();
    if (field_0x124)
        delete field_0x124;
    field_0x124 = 0;
}

void M2MTarget::ZeroInputCallback()
{
}

// Wii also handles state 5 (hide the widget); PS2 keeps only case 1.
void M2MTarget::DialogClosedCallback()
{
    if (field_0x128 == 1)
        ReturnFailureDestination();
}

// The save or load screen (0x37) and its strings.
void M2MTarget::UnloadDialog()
{
    if (field_0x124)
        delete field_0x124;
    field_0x124 = 0;
    PopButtonFilters();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x37);
    field_0x14c.erase(0, (u32)-1);
    for (int i = 0; i < 8; i++)
        field_0x150[i].erase(0, (u32)-1);
}

void M2MTarget::PopButtonFilters()
{
    if (mFilter) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
}
