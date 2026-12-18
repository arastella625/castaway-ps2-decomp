#include "game/ui/targets/tsc6/PLNTarget.h"
#include "game/GameData.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "common/eastl.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIQDTarget.h"

// The picker's titles from the PDA strings, as in CLPTarget. An unknown name gives no string.
// As CLPTarget's: the same screen (0x30).
PLNTarget::~PLNTarget()
{
    UIObjectBaseClean();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x30);
    UIObjectBase::popAptButtonFilter(mFilter);
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "PLNTarget::~PLNTarget");
}

int PLNTarget::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    memset(text, 0, sizeof(text));
    if (UIObjectBase::varcmp("BBS_title", name)) {
        ewcscpy(text, _globals.GetPDAString("header_plans_and_ideas"));
    } else if (UIObjectBase::varcmp("BBS_item", name)) {
        ewcscpy(text, _globals.GetPDAString(PLNIconDataTable[mSelection].mTitle));
    } else if (UIObjectBase::varcmp("BBS_section0", name)) {
        ewcscpy(text, _globals.GetPDAString("header_plans"));
    } else if (UIObjectBase::varcmp("BBS_section1", name)) {
        ewcscpy(text, _globals.GetPDAString("header_object_plans"));
    } else {
        return 0;
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    return (int)result;
}

// CLPTarget::Update's twin, but it also drops the cursor reference and acts only in mode 1.
void PLNTarget::Update()
{
    if (mClosing) {
        delete mChild;
        mChild = 0;
        CURTarget::Instance()->DelVisibilityRef(mCursorRef, "PLNTarget::Update");
        if (_gd.field_0xbc == 1 && mClosing == 1) {
            cXObject::overrideDialogReturnCode = 1;
            H2DTarget::ReleasePause(false);
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
        }
        mClosing = 0;
    }
}

// Wii's name: the movie is ready once its screen has left the screen manager's list.
bool PLNTarget::FlashScreenReady()
{
    return _globals.mScreenManager->IsScreenManaged((UIScreenID)0x30) == 0;
}
