#include "game/ui/targets/tsc6/GOLTarget.h"
#include "game/GameData.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/UIQDTarget.h"

inline GOLTarget::BookTab::BookTab()
{
    mSelectedShader = mShader = mLockedShader = 0x9F93FF74;
    mPageCount = 0;
    mCurrentPage = 0;
    mUnlocked = false;
}

GOLTarget::GOLTarget()
    : field_0x88("GOL_tabIcon%s", 6, 1), field_0x90("GOL_goalText%s", 4, 1), field_0x98("GOL_shdr%s", 4, 1),
      mTab(0)
{
    UI_OBJECT_FUNCTORS(GOLTarget);
    mBankName = "GOLTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("GOL_exists");
    InstallGetVariableCommand("GOL_initialTab");
    InstallGetVariableCommand("GOL_totalTabs");
    InstallGetVariableCommand("GOL_totalUnlockedTabs");
    InstallGetVariableCommand("GOL_pageCount");
    InstallGetVariableCommand("GOL_currentPage");
    InstallSetVariableCommand("GOL_tabChange");
    InstallSetVariableCommand("GOL_cancel");
    InstallSetVariableCommand("GOL_pageChange");
    InstallGetLocalizableCommand("GOL_title");
    InstallGetLocalizableCommand("GOL_tabTitle");
    InstallGetLocalizableCommand("GOL_desc");
    InstallGetLocalizableCommand("GOL_pageNum");
    Install2DObject("GOL_titleIcon", 0x684BB560, 0);
    InstallAudio("GOL_SND_ENTER", 0x374BDCEA);
    InstallAudio("GOL_SND_BROWSE", 0x6E2778B7);
    InstallAudio("GOL_SND_CANCEL", 0x2AAFF358);
    H2DTarget::IncPause(true);
    if (_gd.mHud->mActionMenu)
        _gd.mHud->mActionMenu->CloseMenu(false);
    for (int i = 0; i < 6;) {
        int next = i + 1;
        mTabs[i] = new BookTab;
        BookTab *tab = mTabs[i];
        switch (i) {
        case 0:
            tab->mShader = 0x5B88EC4F;
            tab->mSelectedShader = 0xC56FF1F2;
            break;
        case 3:
            tab->mShader = 0xC281BDF5;
            tab->mSelectedShader = 0xD7DA5E1C;
            break;
        case 1:
            tab->mShader = 0x3A288244;
            tab->mSelectedShader = 0xE492FBB3;
            break;
        case 4:
            tab->mShader = 0xA321D3FE;
            tab->mSelectedShader = 0xF627545D;
            break;
        case 2:
            tab->mShader = 0x95297E49;
            tab->mSelectedShader = 0x2344F668;
            break;
        case 5:
            tab->mShader = 0x0C202FF3;
            tab->mSelectedShader = 0x31F15986;
            break;
        default:
            tab->mShader = 0x4AEFECDD;
            tab->mSelectedShader = 0x78A8F613;
            break;
        }
        tab->mLockedShader = 0x2EE2D2EA;
        if (UISimulatorSupport::IsBookUnlocked(i)) {
            tab->mUnlocked = 1;
            Install2DObject(field_0x88.GetString(i), tab->mShader, 0);
            for (int page = 0; page < 3; page++) {
                if (UISimulatorSupport::IsPageUnlocked(i, page)) {
                    tab->mPages[page].mHasGoals = 1;
                    for (int goal = 0; goal < 4; goal++)
                        tab->mPages[page].mGoalState[goal] = UISimulatorSupport::GetGoalState(i, page, goal);
                    tab->mPageCount++;
                }
            }
        } else {
            Install2DObject(field_0x88.GetString(i), tab->mLockedShader, 0);
        }
        i = next;
    }
    for (int j = 0; j < 4; j++)
        InstallGetLocalizableCommand(field_0x90.GetString(j));
    ChangeTab(0);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x52);
    mFilter = pushAptButtonFilterALL("Goals - GOLTarget");
}

// Wii also gives back its cursor reference after unloading; PS2 does not.
GOLTarget::~GOLTarget()
{
    UIObjectBase::popAptButtonFilter(mFilter);
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x52);
    H2DTarget::ReleasePause(true);
    UIObjectBaseClean();
}

static const char sLoaded[] = "loaded";

int GOLTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("GOL_exists", name)) {
        strcpy(result, sLoaded);
    } else if (varcmp(name, "GOL_initialTab")) {
        Sprintf(result, "%d", mTab);
    } else if (varcmp(name, "GOL_totalTabs")) {
        Sprintf(result, "%d", 6);
    } else if (varcmp(name, "GOL_totalUnlockedTabs")) {
        int count = 0;
        for (int i = 0; i < 6; i++) {
            if (mTabs[i]->mUnlocked)
                count++;
        }
        Sprintf(result, "%d", count);
    } else if (varcmp(name, "GOL_pageCount")) {
        Sprintf(result, "%d", mTabs[mTab]->mPageCount);
    } else if (varcmp(name, "GOL_currentPage")) {
        Sprintf(result, "%d", mTabs[mTab]->mCurrentPage);
    }
    strlen(result);
    return (int)result;
}

// Puts the old tab back to its plain or locked look, opens the new one at its first page with
// goals, and shows it selected.
void GOLTarget::ChangeTab(int tab)
{
    BookTab *current = mTabs[mTab];
    if (current->mUnlocked)
        Install2DObject(field_0x88.GetString(mTab), current->mShader, 0);
    else
        Install2DObject(field_0x88.GetString(mTab), current->mLockedShader, 0);
    mTab = tab;
    BookTab *next = mTabs[tab];
    for (next->mCurrentPage = 0; next->mCurrentPage < 3; next->mCurrentPage++) {
        if (next->mPages[next->mCurrentPage].mHasGoals)
            break;
    }
    Install2DObject(field_0x88.GetString(mTab), next->mSelectedShader, 0);
    UpdateGoalShaders();
}

// Shows each of the open page's four goals in the look its state picks. 0x9F93FF74 is also
// what ActionMenu::DoHide installs on its icon, so likely an empty look.
void GOLTarget::UpdateGoalShaders()
{
    BookTab *tab = mTabs[mTab];
    for (int i = 0; i < 4; i++) {
        switch (tab->mPages[tab->mCurrentPage].mGoalState[i]) {
        case 0:
            Install2DObject(field_0x98.GetString(i), 0x4F15F794, 0);
            break;
        case 1:
            Install2DObject(field_0x98.GetString(i), 0xCBB43EF1, 0);
            break;
        default:
            Install2DObject(field_0x98.GetString(i), 0x9F93FF74, 0);
            break;
        }
    }
}

// The page change moves by the given step to the next page that has goals, if any. The
// Wii also handles "GOL_HoverTab" here; the PS2 has no pointer to hover with.
void GOLTarget::SetVariable(const char *name, const char *value)
{
    if (varcmp("GOL_tabChange", name)) {
        int tab = 0;
        Sscanf(value, "%d", &tab);
        ChangeTab(tab);
    } else if (varcmp("GOL_cancel", name)) {
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1a);
    } else if (varcmp(name, "GOL_pageChange")) {
        int step = 0;
        Sscanf(value, "%d", &step);
        BookTab *tab = mTabs[mTab];
        int page = tab->mCurrentPage;
        for (page += step; page >= 0 && page < 3; page += step) {
            if (tab->mPages[page].mHasGoals) {
                tab->mCurrentPage = page;
                break;
            }
        }
        UpdateGoalShaders();
    }
}

static const char sGoalTab[] = "goal_tab_";

// The text comes from the PDA strings, keyed by tab, page and goal: "goal_tab_1_page_0_goal_2".
// GOL_goalText<n> gives nothing for a goal the page doesn't have.
int GOLTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    char key[256];
    if (varcmp("GOL_title", name)) {
        ewcscpy(text, _globals.GetPDAString("goals"));
    } else if (varcmp("GOL_tabTitle", name)) {
        strcpy(key, sGoalTab);
        char number[16];
        Sprintf(number, "%d", mTab);
        strcat(key, number);
        ewcscpy(text, _globals.GetPDAString(key));
    } else if (varcmp("GOL_desc", name)) {
        Sprintf(key, "goal_tab_%d_page_%d_desc", mTab, mTabs[mTab]->mCurrentPage);
        ewcscpy(text, _globals.GetPDAString(key));
    } else if (varcmp("GOL_pageNum", name)) {
        Sprintf(key, "goal_tab_%d_page_%d", mTab, mTabs[mTab]->mCurrentPage);
        ewcscpy(text, _globals.GetPDAString(key));
    } else if (strncmp("GOL_goalText", name, 12) == 0) {
        const char *goal = name + 12;
        BookTab *tab = mTabs[mTab];
        if (tab->mPages[tab->mCurrentPage].mGoalState[AtoI(goal)] != -1) {
            Sprintf(key, "goal_tab_%d_page_%d_goal_", mTab, tab->mCurrentPage);
            strcat(key, goal);
            ewcscpy(text, _globals.GetPDAString(key));
        }
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}
