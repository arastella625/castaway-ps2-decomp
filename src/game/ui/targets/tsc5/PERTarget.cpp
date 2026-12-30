#include "game/ui/targets/tsc5/PERTarget.h"
#include "game/ui/targets/s2c/R2LTarget.h"
#include "game/ui/targets/s2c/PRGTarget.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/s2c/CSPTarget.h"
#include "game/ui/core/CURTarget.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/GameData.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"

// Arrays, not literals, so that strcpy is called (see TIRTarget.cpp).
static const char sLoaded[] = "loaded";
static const char sFalse[] = "0";

void PERTarget::Update()
{
}

// The movie counts its tabs from 0; the screen's own numbers skip 4. Tab 6 is the first again.
void PERTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("PER_set_tab", name) == 0) {
        int tab = AtoI(value);
        int tabs[7] = { 0, 1, 2, 3, 5, 6, 0 };
        SelectTab(tabs[tab]);
    }
}

int PERTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    *result = 0;
    if (strcmp("PER_exists", name) == 0) {
        mLoaded = 1;
        strcpy(result, sLoaded);
    } else if (strcmp("PER_pet_test", name) == 0) {
        strcpy(result, sFalse);
    }
    strlen(result);
    return (int)result;
}

// No text of its own: an empty string, whatever the name.
int PERTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    *text = 0;
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * 2);
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// Wii's name: the movie is ready once its screen has left the screen manager's list.
bool PERTarget::FlashScreenReady()
{
    return _globals.mScreenManager->IsScreenManaged((UIScreenID)0x34) == 0;
}

PERTarget::PERTarget()
    : mLoaded(0), mFilter(0), mRelationships(0), mSimInfo(0), mProgress(0)
{
    UI_OBJECT_FUNCTORS(PERTarget);
    mBankName = "PERTarget";
    UIObjectBaseInit();
    InstallSetVariableCommand("PER_set_tab");
    InstallGetVariableCommand("PER_exists");
    InstallGetVariableCommand("PER_pet_test");
    Install2DObject("PER_titleIcon", 0xBAC42EE5, 0);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x34);
    mRelationships = new R2LTarget;
    mProgress = new PRGTarget(false);
    mSimInfo = new CSPTarget(CSPTarget::kTab0, false);
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "PERTarget::PERTarget");
}

PERTarget::~PERTarget()
{
    if (mFilter) {
        popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x34);
    delete mSimInfo;
    mSimInfo = 0;
    delete mProgress;
    mProgress = 0;
    delete mRelationships;
    mRelationships = 0;
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1A);
    UIObjectBaseClean();
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "PERTarget::~PERTarget");
}

// Wii: show_tutorial, a file static; inlined on PS2. `last` is the tutorial's last page.
static inline void show_tutorial(int index, char *title, char *body, bool last)
{
    if (_gd.mHud)
        _gd.mHud->TryCreateTutorialDialog(
            (UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex)index, title, body, false, last,
            PERTarget::tutorial_dialog_callback);
}

// The next page of the wish and relationship tutorials, once one is closed.
void PERTarget::tutorial_dialog_callback(int selection)
{
    switch (m_HelpIndex) {
    case 0x33:
        m_HelpSubIndex++;
        if (m_HelpSubIndex == 1)
            show_tutorial(0x33, "wf_help_title", "wf_help_summary2_body", false);
        else if (m_HelpSubIndex == 2)
            show_tutorial(0x33, "wf_help_title", "wf_help_body", true);
        break;
    case 0x34:
        show_tutorial(0x34, "rel_help_title", "rel_help_body", true);
        break;
    }
}

// Turns the last tab's icon off, then the new one's on with its tutorial.
void PERTarget::SelectTab(u32 tab)
{
    switch (m_lastTab) {
    case 0:
    case 4:
    case 7:
        break;
    case 1:
        mRelationships->SetTabState(false);
        break;
    case 2:
        mSimInfo->ChangeSelectedTab(CSPTarget::kTab0, false);
        break;
    case 3:
        mSimInfo->ChangeSelectedTab(CSPTarget::kTab1, false);
        break;
    case 5:
        mSimInfo->ChangeSelectedTab(CSPTarget::kTab2, false);
        break;
    case 6:
        mProgress->SetTabState(false);
        break;
    }
    m_lastTab = tab;
    switch (tab) {
    case 0:
        m_HelpSubIndex = 0;
        m_HelpIndex = 0x33;
        show_tutorial(0x33, "wf_help_title", "wf_help_summary_body", false);
        break;
    case 1:
        mRelationships->SetTabState(true);
        m_HelpSubIndex = 0;
        m_HelpIndex = 0x34;
        show_tutorial(0x34, "rel_help_title", "rel_help_summary_body", false);
        break;
    case 2:
        mSimInfo->ChangeSelectedTab(CSPTarget::kTab0, true);
        m_HelpSubIndex = 0;
        m_HelpIndex = 0x35;
        show_tutorial(0x35, "career_help_title", "career_help_body", true);
        break;
    case 3:
        mSimInfo->ChangeSelectedTab(CSPTarget::kTab1, true);
        m_HelpSubIndex = 0;
        m_HelpIndex = 0x36;
        show_tutorial(0x36, "skill_help_title", "skill_help_body", true);
        break;
    case 5:
        mSimInfo->ChangeSelectedTab(CSPTarget::kTab2, true);
        m_HelpSubIndex = 0;
        m_HelpIndex = 0x37;
        show_tutorial(0x37, "personality_help_title", "personality_help_body", true);
        break;
    case 6:
        mProgress->SetTabState(true);
        break;
    case 4:
    case 7:
        break;
    }
}
