#include "game/ui/targets/tsc6/COLTarget.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"

// Arrays, not literals, so that strcpy is called (see TIRTarget.cpp).
static const char sLoaded[] = "loaded";

COLTarget::COLTarget() : mShaderNames("COL_shdr%s", 9, 1)
{
    UI_OBJECT_FUNCTORS(COLTarget);
    mBankName = "COLTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("COL_exists");
    InstallGetVariableCommand("COL_totalCount");
    InstallGetVariableCommand("COL_setCounts");
    InstallGetVariableCommand("COL_initialTab");
    InstallGetVariableCommand("COL_totalTabs");
    InstallSetVariableCommand("COL_tabChange");
    InstallSetVariableCommand("COL_cancel");
    InstallGetLocalizableCommand("COL_desc");
    InstallGetLocalizableCommand("COL_title");
    InstallGetLocalizableCommand("COL_tabTitle");
    InstallGetLocalizableCommand("COL_empty_msg");
    Install2DObject("COL_titleIcon", 0x41AE6FAB, 0);
    Install2DObject("COL_tabIcon0", 0xA74E337D, 0);
    Install2DObject("COL_tabIcon1", 0x0AF9FD4C, 0);
    InstallAudio("COL_SND_ENTER", 0x4C1C1203);
    InstallAudio("COL_SND_BROWSE", 0x93914889);
    InstallAudio("COL_SND_CANCEL", 0x2AAFF358);
    ChangeTab(0, true);
    mFilter = _globals.mAptViewer->PushAptButtonFilter(mBankName);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0xA);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0x27);
    _globals.mAptViewer->AddCmdToAptButtonFilter(mFilter, (ECTRL_CMD)0x28);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x49);
}

COLTarget::~COLTarget()
{
    _globals.mAptViewer->PopAptButtonFilter(mFilter);
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x49);
    UIObjectBaseClean();
}

int COLTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("COL_exists", name)) {
        strcpy(result, sLoaded);
    } else if (varcmp(name, "COL_totalCount")) {
        int count = GetNumberOfPiecesThisTab();
        Sprintf(result, "%d", count);
    } else if (varcmp(name, "COL_setCounts")) {
        char *counts = GetCountsString();
        SimsAptFreeFunc(result);
        result = counts;
    } else if (varcmp(name, "COL_initialTab")) {
        Sprintf(result, "%d", mTab);
    } else if (varcmp(name, "COL_totalTabs")) {
        Sprintf(result, "%d", 2);
    }
    strlen(result);
    return (int)result;
}

int COLTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (varcmp("COL_desc", name)) {
        switch (mTab) {
        case 0:
        default:
            ewcscpy(text, _globals.GetPDAString("heiroglyphics_complete_msg"));
            break;
        case 1:
            ewcscpy(text, _globals.GetPDAString("treasure_map_complete_msg"));
            break;
        }
    } else if (varcmp("COL_title", name)) {
        ewcscpy(text, _globals.GetPDAString("header_collectibles"));
    } else if (varcmp("COL_tabTitle", name)) {
        switch (mTab) {
        case 0:
        default:
            ewcscpy(text, _globals.GetPDAString("header_hieroglyphics"));
            break;
        case 1:
            ewcscpy(text, _globals.GetPDAString("header_treasure_map"));
            break;
        }
    } else if (varcmp("COL_empty_msg", name)) {
        switch (mTab) {
        case 0:
        default:
            ewcscpy(text, _globals.GetPDAString("no_hieroglyphics_found"));
            break;
        case 1:
            ewcscpy(text, _globals.GetPDAString("no_treasure_maps_found"));
            break;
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

// The open tab's icon is the lit one; the pieces' pictures are only installed on request.
void COLTarget::ChangeTab(int tab, bool installPieces)
{
    mTab = tab;
    switch (tab) {
    default:
        mTab = 0;
    case 0:
        Install2DObject("COL_tabIcon0", 0x96277EA5, 0);
        Install2DObject("COL_tabIcon1", 0x0AF9FD4C, 0);
        if (installPieces) {
            for (int i = 0; i < 9; i++)
                Install2DObject(mShaderNames.GetString(i), m_heiroglyphics_shaders[i], 0);
        }
        break;
    case 1:
        Install2DObject("COL_tabIcon0", 0xA74E337D, 0);
        Install2DObject("COL_tabIcon1", 0xB3F22D40, 0);
        if (installPieces) {
            for (int i = 0; i < 9; i++)
                Install2DObject(mShaderNames.GetString(i), m_treasure_map_shaders[i], 0);
        }
        break;
    }
}

// Nine for either tab: the switch on mTab is Wii's.
inline int COLTarget::GetNumberOfPiecesThisTab()
{
    if (mTab == 0)
        return 9;
    else
        return 9;
}

// A 1 for each piece the tribe has and a 0 for each it lacks, with commas, for the movie.
char *COLTarget::GetCountsString()
{
    int pieces = 0;
    InventoryItems *inventory = InventoryItems::GetTribeInventoryOutOfLine();
    if (inventory) {
        switch (mTab) {
        case 0:
            pieces = inventory->GetHieroglyphPieceCount();
            break;
        case 1:
            pieces = inventory->GetTreasureMapPieceCount();
            break;
        }
    }
    int count = GetNumberOfPiecesThisTab();
    int size = count * 3 + 1;
    char *text = (char *)SimsAptMalloc(size);
    memset(text, 0, size);
    char *end = text;
    for (int i = 1; i <= count; i++) {
        if (pieces >= i)
            Sprintf(end, "%d,", 1);
        else
            Sprintf(end, "%d,", 0);
        end += strlen(end);
    }
    return text;
}

void COLTarget::SetVariable(const char *name, const char *value)
{
    if (varcmp("COL_tabChange", name)) {
        int tab = 0;
        Sscanf(value, "%d", &tab);
        ChangeTab(tab, true);
    } else if (varcmp("COL_cancel", name)) {
        StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1A);
    }
}

void COLTarget::Update()
{
}
