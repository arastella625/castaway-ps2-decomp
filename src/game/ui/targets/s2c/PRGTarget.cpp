#include "game/ui/targets/s2c/PRGTarget.h"
#include "common/StringFunctions.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/targets/s2c/CareerStats.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/core/UIScreenManager.h"
#include "base/core/ewcs.h"
#include "game/GameData.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/ui/core/MoneyString.h"
#include "game/ui/core/UIQDTarget.h"


// The C library's character classes (0x509428), as its isdigit macro reads them.
extern "C" const char _ctype_[];
#define isdigit(c) ((_ctype_ + 1)[(int)(c)] & 4)

PRGTarget::PRGTarget(bool loadScreen)
    : mLoaded(false)
{
    UI_OBJECT_FUNCTORS(PRGTarget);
    mBankName = "PRGTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("PRG_exists");
    InstallGetVariableCommand("PRG_Sections");
    InstallSetVariableCommand("PRG_CANCEL_BUTTON");
    InstallSetVariableCommand(PRG_CLOSE_MENU);
    InstallSetVariableCommand("PRG_Cancel");
    InstallGetLocalizableCommand("PRG_title");
    InstallGetLocalizableCommand("PRG_aspiration_title");
    InstallGetLocalizableCommand("PRG_aspiration_value");
    InstallGetLocalizableCommand("PRG_overall_title");
    InstallGetLocalizableCommand("PRG_overall_value");
    InstallGetLocalizableCommand("PRG_Section0");
    InstallGetLocalizableCommand("PRG_Section1");
    InstallGetLocalizableCommand("PRG_Section2");
    InstallGetLocalizableCommand("PRG_Stat0");
    InstallGetLocalizableCommand("PRG_Stat1");
    InstallGetLocalizableCommand("PRG_Stat2");
    InstallGetLocalizableCommand("PRG_Stat3");
    InstallGetLocalizableCommand("PRG_Stat4");
    InstallGetLocalizableCommand("PRG_Stat5");
    InstallGetLocalizableCommand("PRG_Stat6");
    InstallGetLocalizableCommand("PRG_Stat7");
    InstallGetLocalizableCommand("PRG_Stat8");
    InstallGetLocalizableCommand("PRG_Stat9");
    InstallGetLocalizableCommand("PRG_Stat10");
    InstallGetLocalizableCommand("PRG_Stat11");
    InstallGetLocalizableCommand("PRG_Stat12");
    InstallGetLocalizableCommand("PRG_StatVal0");
    InstallGetLocalizableCommand("PRG_StatVal1");
    InstallGetLocalizableCommand("PRG_StatVal2");
    InstallGetLocalizableCommand("PRG_StatVal3");
    InstallGetLocalizableCommand("PRG_StatVal4");
    InstallGetLocalizableCommand("PRG_StatVal5");
    InstallGetLocalizableCommand("PRG_StatVal6");
    InstallGetLocalizableCommand("PRG_StatVal7");
    InstallGetLocalizableCommand("PRG_StatVal8");
    InstallGetLocalizableCommand("PRG_StatVal9");
    InstallGetLocalizableCommand("PRG_StatVal10");
    InstallGetLocalizableCommand("PRG_StatVal11");
    InstallGetLocalizableCommand("PRG_StatVal12");
    Install2DObject("PRG_TabIcon0", 0xA852CC9E, 0);
    InstallAudio("PRG_SndCancel", 0x2AAFF358);
    if (loadScreen)
        _globals.mScreenManager->LoadUIScreen((UIScreenID)0x2B);
    mFilter = pushAptButtonFilterALL("PRGTarget");
}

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

// The seven skills are person data words 8 to 11, 14, 16 and 17, 100 to the point.
int GetIndividualTotalSkillPoints()
{
    Neighbor *neighbor = _gd.GetPlayer()->GetSelectedNeighbor();
    int total = 0;
    if (neighbor) {
        total = neighbor->GetNeighborPersonData(9) / 100 + neighbor->GetNeighborPersonData(11) / 100 +
            neighbor->GetNeighborPersonData(10) / 100 + neighbor->GetNeighborPersonData(16) / 100 +
            neighbor->GetNeighborPersonData(17) / 100 + neighbor->GetNeighborPersonData(14) / 100 +
            neighbor->GetNeighborPersonData(8) / 100;
    }
    return total;
}

int GetIndividualMaxedSkills()
{
    Neighbor *neighbor = _gd.GetPlayer()->GetSelectedNeighbor();
    if (neighbor) {
        return (neighbor->GetNeighborPersonData(9) == 1000) +
            (neighbor->GetNeighborPersonData(11) == 1000) +
            (neighbor->GetNeighborPersonData(10) == 1000) +
            (neighbor->GetNeighborPersonData(16) == 1000) +
            (neighbor->GetNeighborPersonData(17) == 1000) +
            (neighbor->GetNeighborPersonData(14) == 1000) +
            (neighbor->GetNeighborPersonData(8) == 1000);
    }
    return 0;
}

int GetIndividualTotalSkillPointsPossible()
{
    return 70;
}

int GetIndividualMaxedSkillsPossible()
{
    return 7;
}

static const u16 sProg[] = { 'P', 'r', 'o', 'g', 0 };
static const u16 sSlash[] = { '/', 0 };

int PRGTarget::GetLocalizable(const char *name)
{
    if (isdigit(name[0]))
        name++;
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (varcmp("PRG_Text", name)) {
        ewcscpy(text, sProg);
    } else if (varcmp("PRG_title", name)) {
        ewcscpy(text, _globals.GetPDAString("header_progress"));
    } else if (varcmp("PRG_aspiration_title", name)) {
        ewcscpy(text, _globals.GetPDAString("unlock_aspiration"));
    } else if (varcmp("PRG_aspiration_value", name)) {
        int points = GetNeighborhood()->GetTotalAspirationPoints();
        StackString2<256> money;
        GetMoneyString(points, money, MONEY_STRING_0);
        ewcscpy(text, money.c_str());
    } else if (varcmp("PRG_overall_title", name)) {
        ewcscpy(text, _globals.GetPDAString("unlock_overall"));
    } else if (varcmp("PRG_overall_value", name)) {
    } else if (strncmp("PRG_Section", name, 11) == 0) {
        int section = 0;
        Sscanf(name, "PRG_Section%d", &section);
        section += field_0x94;
        switch (section) {
        case 0:
            ewcscpy(text, _globals.GetPDAString("stats_individual"));
            break;
        case 1:
            ewcscpy(text, _globals.GetPDAString("stats_family"));
            break;
        case 2:
            ewcscpy(text, _globals.GetPDAString("stats_town"));
            break;
        }
    } else if (strncmp("PRG_StatVal", name, 11) == 0) {
        int stat = 0;
        Sscanf(name, "PRG_StatVal%d", &stat);
        stat += field_0x90;
        int value = m_StatusFetchers[stat].mGetValue();
        makeNumberString(value, text);
        int maximum = m_StatusFetchers[stat].mGetMaximum();
        if (maximum > 0) {
            u16 number[32];
            makeNumberString(maximum, number);
            ewcscat(text, sSlash);
            ewcscat(text, number);
        } else {
            makeMoneyString(value, text, false);
        }
    } else if (strncmp("PRG_Stat", name, 8) == 0) {
        int stat = 0;
        Sscanf(name, "PRG_Stat%d", &stat);
        stat += field_0x90;
        ewcscpy(text, _globals.GetPDAString(m_StatusFetchers[stat].mName));
    } else if (varcmp("PRG_HelpButton", name)) {
        ewcscpy(text, _globals.GetNewUIString("callout_help", 0));
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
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

// The tab's icon, lit while the tab is the open one.
void PRGTarget::SetTabState(bool selected)
{
    if (selected)
        Install2DObject("PRG_TabIcon0", 0xBAA6B16E, 0);
    else
        Install2DObject("PRG_TabIcon0", 0xA852CC9E, 0);
}
