#include "game/ui/targets/s2c/CSPTarget.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/cas/Zodiac.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

// Wii's names.
extern const u32 CSP_JobIconIds[4];     // 0x4CEA20
extern const u32 CSP_TabIconIds[3];     // 0x4CE9D8
extern const u32 CSP_ZodiacIconIds[13]; // 0x4CE9E8, by ComputeZodiacSign's number
extern const u32 CSP_SkillIconIds[6];   // 0x4CEA30
static const char CSP_JobIcon[] = "CSP_JobIcon";
// Arrays, not literals, so that strcpy is called (see TIRTarget.cpp).
static const char sLoaded[] = "loaded";
static const char sZero[] = "0";
static const char sOne[] = "1";

CSPTarget::CSPTarget(eTabs tab, bool load) : mLoaded(false)
{
    UI_OBJECT_FUNCTORS(CSPTarget);
    mBankName = "CSPTarget";
    UIObjectBaseInit();
    mFilter = pushAptButtonFilterALL("CSPTarget");
    InstallGetVariableCommand("CSP_exists");
    InstallGetVariableCommand("CSP_CancelEnabled");
    InstallGetVariableCommand("CSP_HasJob");
    InstallGetVariableCommand("CSP_SkillValue0");
    InstallGetVariableCommand("CSP_SkillValue1");
    InstallGetVariableCommand("CSP_SkillValue2");
    InstallGetVariableCommand("CSP_SkillValue3");
    InstallGetVariableCommand("CSP_SkillValue4");
    InstallGetVariableCommand("CSP_SkillValue5");
    InstallGetVariableCommand("CSP_SkillValue6");
    InstallGetVariableCommand("CSP_IsMale");
    InstallGetVariableCommand("CSP_TraitVal0");
    InstallGetVariableCommand("CSP_TraitVal1");
    InstallGetVariableCommand("CSP_TraitVal2");
    InstallGetVariableCommand("CSP_TraitVal3");
    InstallGetVariableCommand("CSP_TraitVal4");
    InstallSetVariableCommand("CSP_Cancel");
    InstallSetVariableCommand("CSP_CurrTab");
    InstallSetVariableCommand("CSP_ShowHelp");
    InstallGetLocalizableCommand("CSP_JobName");
    InstallGetLocalizableCommand("CSP_JobTime");
    InstallGetLocalizableCommand("CSP_JobDescription");
    InstallGetLocalizableCommand("CSP_SkillName0");
    InstallGetLocalizableCommand("CSP_SkillName1");
    InstallGetLocalizableCommand("CSP_SkillName2");
    InstallGetLocalizableCommand("CSP_SkillName3");
    InstallGetLocalizableCommand("CSP_SkillName4");
    InstallGetLocalizableCommand("CSP_SkillName5");
    InstallGetLocalizableCommand("CSP_SkillName6");
    InstallGetLocalizableCommand("CSP_SkillValueText0");
    InstallGetLocalizableCommand("CSP_SkillValueText1");
    InstallGetLocalizableCommand("CSP_SkillValueText2");
    InstallGetLocalizableCommand("CSP_SkillValueText3");
    InstallGetLocalizableCommand("CSP_SkillValueText4");
    InstallGetLocalizableCommand("CSP_SkillValueText5");
    InstallGetLocalizableCommand("CSP_SkillValueText6");
    InstallGetLocalizableCommand("CSP_ZodiacSignName");
    InstallGetLocalizableCommand("CSP_GenCode");
    if (UISimulatorSupport::SelectedSimIsPet()) {
        Install2DObject("CSP_TabIcon0", 0x68D8B4DB, 0);
    } else {
        Install2DObject("CSP_TabIcon0", CSP_TabIconIds[0], 0);
        Install2DObject("CSP_TabIcon1", CSP_TabIconIds[1], 0);
        Install2DObject("CSP_TabIcon2", CSP_TabIconIds[2], 0);
    }
    Install2DObject("CSP_SkillIcon0", CSP_SkillIconIds[0], 0);
    Install2DObject("CSP_SkillIcon1", CSP_SkillIconIds[1], 0);
    Install2DObject("CSP_SkillIcon2", CSP_SkillIconIds[2], 0);
    Install2DObject("CSP_SkillIcon3", CSP_SkillIconIds[3], 0);
    Install2DObject("CSP_SkillIcon4", CSP_SkillIconIds[4], 0);
    Install2DObject("CSP_SkillIcon5", CSP_SkillIconIds[5], 0);
    InstallAudio("CSP_SndTabChanged", 0x93914889);
    InstallAudio("CSP_SndCancel", 0x76D81C2A);
    InstallAudio("CSP_Browse", 0x64AC15);
    mTab = (eTabs)-1;
    Neighbor *neighbor = 0;
    if (_globals.mPlayerPerson)
        neighbor = _globals.mPlayerPerson->mNeighbor;
    if (neighbor) {
        SetupSkills(neighbor);
        SetupJob(neighbor);
        SetupPersonality(neighbor);
    }
    if (load)
        _globals.mScreenManager->LoadUIScreen((UIScreenID)0x27);
    ChangeSelectedTab(tab, false);
}

CSPTarget::~CSPTarget()
{
    if (mFilter) {
        popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    if (mLoaded)
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x27);
    UIObjectBaseClean();
}

int CSPTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("CSP_HasJob", name)) {
        if (mJob == 4)
            Sprintf(result, sZero);
        else
            Sprintf(result, sOne);
    } else if (strncmp("CSP_SkillValue", name, 14) == 0) {
        int index = -1;
        Sscanf(name, "CSP_SkillValue%i", &index);
        int value = mSkills[index];
        if (value > 10)
            value = 10;
        Sprintf(result, "%i", value);
    } else if (strncmp("CSP_TraitVal", name, 12) == 0) {
        int index = -1;
        Sscanf(name, "CSP_TraitVal%i", &index);
        if (UISimulatorSupport::SelectedSimIsPet()) {
            // A pet's trait shows as one of three.
            int value = mTraits[index];
            strcpy(result, sZero);
            if (value >= 0 && value <= 10) {
                int levels[11] = { 0, 0, 0, 0, 1, 1, 1, 2, 2, 2, 2 };
                Sprintf(result, "%i", levels[value]);
            }
        } else {
            Sprintf(result, "%i", mTraits[index]);
        }
    } else if (varcmp("CSP_IsMale", name)) {
        strcpy(result, _globals.mPlayerPerson->IsMale() ? sOne : sZero);
    } else if (varcmp("CSP_CancelEnabled", name)) {
        Sprintf(result, "%d", mHelpDialog.mOpen == false);
    } else if (varcmp("CSP_exists", name)) {
        mLoaded = true;
        strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}

int CSPTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (varcmp("CSP_JobName", name)) {
        switch (mJob) {
        case 2:
            if (mIsMale)
                ewcscpy(text, _globals.GetPDAString("job_fisherman_m"));
            else
                ewcscpy(text, _globals.GetPDAString("job_fisherman_f"));
            break;
        case 0:
            if (mIsMale)
                ewcscpy(text, _globals.GetPDAString("job_collector_m"));
            else
                ewcscpy(text, _globals.GetPDAString("job_collector_f"));
            break;
        case 3:
            if (mIsMale)
                ewcscpy(text, _globals.GetPDAString("job_gatherer_m"));
            else
                ewcscpy(text, _globals.GetPDAString("job_gatherer_f"));
            break;
        case 1:
            if (mIsMale)
                ewcscpy(text, _globals.GetPDAString("job_cook_m"));
            else
                ewcscpy(text, _globals.GetPDAString("job_cook_f"));
            break;
        default:
            ewcscpy(text, _globals.GetPDAString("job_none"));
            break;
        }
    } else if (varcmp("CSP_JobTime", name)) {
        switch (mJob) {
        case 2:
            ewcscpy(text, _globals.GetPDAString("job_time_once"));
            break;
        case 0:
            ewcscpy(text, _globals.GetPDAString("job_time_once"));
            break;
        case 3:
            ewcscpy(text, _globals.GetPDAString("job_time_once"));
            break;
        case 1:
            ewcscpy(text, _globals.GetPDAString("job_time_twice"));
            break;
        default:
            ewcscpy(text, (const u16 *)"\0");
            break;
        }
    } else if (varcmp("CSP_JobDescription", name)) {
        switch (mJob) {
        case 2:
            ewcscpy(text, _globals.GetPDAString("job_desc_fisherman"));
            break;
        case 0:
            ewcscpy(text, _globals.GetPDAString("job_desc_collector"));
            break;
        case 3:
            ewcscpy(text, _globals.GetPDAString("job_desc_gatherer"));
            break;
        case 1:
            ewcscpy(text, _globals.GetPDAString("job_desc_cook"));
            break;
        default:
            ewcscpy(text, (const u16 *)"\0");
            break;
        }
    } else if (strncmp("CSP_SkillName", name, 13) == 0) {
        int index = -1;
        Sscanf(name, "CSP_SkillName%i", &index);
        switch (index) {
        case 3:
            ewcscpy(text, _globals.GetWantFearCategoryString(3, 0x11));
            break;
        case 2:
            ewcscpy(text, _globals.GetWantFearCategoryString(3, 0xB));
            break;
        case 6:
            ewcscpy(text, _globals.GetWantFearCategoryString(3, 9));
            break;
        case 0:
            ewcscpy(text, _globals.GetWantFearCategoryString(3, 0xA));
            break;
        case 5:
            ewcscpy(text, _globals.GetWantFearCategoryString(3, 0xF));
            break;
        case 4:
            ewcscpy(text, _globals.GetWantFearCategoryString(3, 0x12));
            break;
        case 1:
            ewcscpy(text, _globals.GetWantFearCategoryString(3, 0xC));
            break;
        }
    } else if (strncmp("CSP_SkillValueText", name, 18) == 0) {
        int index = -1;
        Sscanf(name, "CSP_SkillValueText%i", &index);
        int value = mSkills[index];
        if (value > 10)
            value = 10;
        if (text) {
            char number[32];
            memset(number, 0, sizeof(number));
            int length = Sprintf(number, "%d", value);
            UTF8ToUCS2(number, length + 1, text);
        }
    } else if (varcmp("CSP_ZodiacSignName", name)) {
        mZodiacName.length();
        ewcscpy(text, mZodiacName.c_str());
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

// Person data 0x20 is the job: 1, 2, 4 and 5 have an icon.
void CSPTarget::SetupJob(Neighbor *neighbor)
{
    mJob = neighbor->GetNeighborPersonData(0x20);
    switch (mJob) {
    case 1:
        mJob = 0;
        break;
    case 2:
        mJob = 1;
        break;
    case 4:
        mJob = 2;
        break;
    case 5:
        mJob = 3;
        break;
    default:
        mJob = 4;
        break;
    }
    if (mJob != 4)
        Install2DObject(CSP_JobIcon, CSP_JobIconIds[mJob], 0);
    mIsMale = neighbor->mPerson->IsMale();
}

// Each tab's icon, lit while it is the open one. A pet has one tab, so its last tab's icon goes
// in the first place.
void CSPTarget::ChangeSelectedTab(eTabs tab, bool selected)
{
    switch (tab) {
    case kTab0:
        if (selected)
            Install2DObject("CSP_TabIcon0", 0x6C2DE84F, 0);
        else
            Install2DObject("CSP_TabIcon0", 0xA87EAD52, 0);
        break;
    case kTab1:
        if (selected)
            Install2DObject("CSP_TabIcon1", 0xA6572A1E, 0);
        else
            Install2DObject("CSP_TabIcon1", 0xCF14D7A6, 0);
        break;
    case kTab2:
        if (UISimulatorSupport::SelectedSimIsPet()) {
            if (selected)
                Install2DObject("CSP_TabIcon0", 0x267C6745, 0);
            else
                Install2DObject("CSP_TabIcon0", 0x68D8B4DB, 0);
        } else {
            if (selected)
                Install2DObject("CSP_TabIcon2", 0x81C087D2, 0);
            else
                Install2DObject("CSP_TabIcon2", 0x50742F54, 0);
        }
        break;
    }
    mTab = tab;
}

void CSPTarget::SetupSkills(const Neighbor *neighbor)
{
    int value;
    value = neighbor->GetNeighborPersonData(0x10);
    mSkills[3] = value / 100;
    value = neighbor->GetNeighborPersonData(0xA);
    mSkills[2] = value / 100;
    value = neighbor->GetNeighborPersonData(9);
    mSkills[0] = value / 100;
    value = neighbor->GetNeighborPersonData(8);
    mSkills[6] = value / 100;
    value = neighbor->GetNeighborPersonData(0xE);
    mSkills[5] = value / 100;
    value = neighbor->GetNeighborPersonData(0x11);
    mSkills[4] = value / 100;
    value = neighbor->GetNeighborPersonData(0xB);
    mSkills[1] = value / 100;
}

void CSPTarget::SetupPersonality(Neighbor *neighbor)
{
    mZodiac = ComputeZodiacSign(neighbor->GetPersonDataArray());
    mZodiacName = GetZodiacName(mZodiac);
    if (mZodiac >= 0 && mZodiac <= 12)
        Install2DObject("CSP_ZodiacIcon", CSP_ZodiacIconIds[mZodiac], 0);
    else
        Install2DObject("CSP_ZodiacIcon", get_blank_shader_id(), 0);
    mTraits[0] = neighbor->GetNeighborPersonData(5);
    mTraits[1] = neighbor->GetNeighborPersonData(1);
    mTraits[2] = neighbor->GetNeighborPersonData(4);
    mTraits[3] = neighbor->GetNeighborPersonData(6);
    mTraits[4] = neighbor->GetNeighborPersonData(2);
    for (int i = 0; i < 5; i++)
        mTraits[i] /= 100;
}

void CSPTarget::SetVariable(const char *name, const char *value)
{
    if (varcmp("CSP_Cancel", name)) {
        if (!mHelpDialog.mOpen && _globals.mRouter)
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1A);
    } else if (varcmp("CSP_ShowHelp", name)) {
    } else if (varcmp("CSP_CurrTab", name)) {
        ChangeSelectedTab((eTabs)AtoI(value), true);
    }
}

void CSPTarget::onHelpDialogSelection(int selection)
{
}
