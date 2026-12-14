#include "game/ui/targets/s2c/PRGTarget.h"
#include "common/StringFunctions.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/core/UIScreenManager.h"

PRGTarget::~PRGTarget()
{
    if (mFilter != 0) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    if (mLoaded)
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x2b);
    UIObjectBaseClean();
}

void PRGTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp(PRG_CLOSE_MENU, name) == 0 || strcmp("PRG_Cancel", name) == 0)
        Shutdown();
    else if (strcmp("PRG_CANCEL_BUTTON", name) == 0)
        OnCancelKeyPressed(name, value);
}

// String arrays, not literals: strcpy from a literal is expanded inline, and the game calls it.
static const char sPetSections[] = "4,6";
static const char sSimSections[] = "2,4,6";
static const char sLoaded[] = "loaded";

// "PRG_Sections" lists the sections Flash shows: a pet has no section 2.
int PRGTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("PRG_Sections", name) == 0) {
        if (UISimulatorSupport::SelectedSimIsPet()) {
            strcpy(result, sPetSections);
            field_0x90 = 2;
            field_0x94 = 1;
        } else {
            strcpy(result, sSimSections);
            field_0x94 = 0;
            field_0x90 = 0;
        }
    } else if (strcmp("PRG_exists", name) == 0) {
        mLoaded = true;
        strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}

// Both leave the screen for flow state 0x1A.
void PRGTarget::OnCancelKeyPressed(const char *name, const char *value)
{
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1a);
}

void PRGTarget::Shutdown()
{
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1a);
}