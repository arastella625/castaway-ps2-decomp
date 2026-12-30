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
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/tsc6/KFTTarget.h"

// Arrays, not literals, so that strcpy is called (see TIRTarget.cpp).
static const char sLoaded[] = "loaded";
static const char sTrue[] = "1";
static const char sFalse[] = "0";

PLNTarget::PLNTarget()
    : mFilter(0), mChild(0), mClosing(0)
{
    mSelection = PLNLastIndex;
    KFTTarget::m_planCrafted = 0;
    UI_OBJECT_FUNCTORS(PLNTarget);
    mBankName = "PLNTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("PLN_ItemCount");
    InstallGetVariableCommand("PLN_SelectedCell");
    InstallSetVariableCommand("tsc5_catalog_sections_ready");
    InstallSetVariableCommand("BBS_Hilite");
    InstallSetVariableCommand("BBS_Hit");
    InstallSetVariableCommand("BBS_Cancel");
    InstallGetVariableCommand("BBS_exists");
    InstallGetVariableCommand("BBS_config");
    InstallGetVariableCommand("BBS_iniSelect");
    InstallGetVariableCommand("BBS_horiz");
    InstallGetVariableCommand("BBS_noTitle");
    InstallGetLocalizableCommand("BBS_title");
    InstallGetLocalizableCommand("BBS_section0");
    InstallGetLocalizableCommand("BBS_section1");
    InstallGetLocalizableCommand("BBS_item");
    Install2DObject("BBS_titleIcn", 0x9A08339E, 0);
    InstallAudio("BBS_SndShow", 0x4C1C1203);
    InstallAudio("BBS_SndHide", 0xA9FA57FC);
    InstallAudio("BBS_SndBrowse", 0x0064AC15);
    InstallAudio("BBS_SndHit", 0x374BDCEA);
    InstallAudio("BBS_SndCancel", 0x2AAFF358);
    InstallAudio("BBS_SndError", 0x3804219F);
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    mFilter = pushAptButtonFilterALL("PLNTarget");
    for (int i = 0; i < 15; i++) {
        Install2DObject(PLNIconDataTable[i].mIconName, PLNIconDataTable[i].mIcon, 0);
        InstallGetVariableCommand(PLNIconDataTable[i].mVariableName);
    }
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x30);
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "PLNTarget::PLNTarget");
}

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

// Opens the crafting screen on the plan picked; KFTNotifyComplete says how it closed.
void PLNTarget::SetVariable(const char *name, const char *value)
{
    if (UIObjectBase::varcmp("BBS_Hit", name)) {
        if (mChild)
            return;
        PLNLastIndex = mSelection;
        mClosing = 0;
        switch (PLNIconDataTable[mSelection].field_0x10) {
        case 0:
            mChild = new KFTTarget(4, this);
            break;
        case 1:
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2d);
            break;
        case 2:
            mChild = new KFTTarget(3, this);
            break;
        case 3:
            mChild = new KFTTarget(6, this);
            break;
        case 4:
            mChild = new KFTTarget(7, this);
            break;
        case 5:
            mChild = new KFTTarget(8, this);
            break;
        case 6:
            mChild = new KFTTarget(9, this);
            break;
        case 7:
            mChild = new KFTTarget(10, this);
            break;
        case 8:
            mChild = new KFTTarget(11, this);
            break;
        case 9:
            mChild = new KFTTarget(12, this);
            break;
        case 10:
            mChild = new KFTTarget(13, this);
            break;
        case 11:
            mChild = new KFTTarget(14, this);
            break;
        case 13:
            mChild = new KFTTarget(15, this);
            break;
        case 12:
            mChild = new KFTTarget(17, this);
            break;
        case 14:
            mChild = new KFTTarget(16, this);
            break;
        case 15:
        default:
            UIAUDIO::Instance()->PlaySound(0x3804219f);
            break;
        }
        if (mChild)
            CURTarget::Instance()->AddVisibilityRef(mCursorRef, "PLNTarget::SetVariable");
    } else if (UIObjectBase::varcmp("BBS_Cancel", name)) {
        if (_gd.field_0xbc == 1) {
            cXObject::overrideDialogReturnCode = 0;
            H2DTarget::ReleasePause(false);
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
        } else {
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1a);
        }
    } else if (UIObjectBase::varcmp("tsc5_catalog_sections_ready", name)) {
    } else if (UIObjectBase::varcmp("BBS_Hilite", name)) {
        int column = 0;
        int row = 0;
        Sscanf(value, "%d_%d", &column, &row);
        if (column == 0)
            mSelection = row;
        else
            mSelection = row + 10;
        PLNLastIndex = mSelection;
    } else if (UIObjectBase::varcmp("KFTNotifyComplete", name)) {
        Sscanf(value, "%d", &mClosing);
        mClosing++;
    }
}

// The grid's layout for the movie: two sections of ten, five to a row. BBS_usable_ asks
// whether the player knows a plan of the entry's kind here; mode 2 is all of the clothing.
int PLNTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x80);
    memset(value, 0, 0x80);
    if (UIObjectBase::varcmp("BBS_exists", name)) {
        strcpy(value, sLoaded);
    } else if (UIObjectBase::varcmp("BBS_config", name)) {
        Sprintf(value, "%d,%d", 10, 5);
    } else if (UIObjectBase::varcmp("BBS_iniSelect", name)) {
        if (mSelection < 10)
            Sprintf(value, "%d_%02d", 0, mSelection);
        else
            Sprintf(value, "%d_%02d", 1, mSelection - 10);
    } else if (strncmp(name, "BBS_usable_", 11) == 0) {
        int column = 0;
        int row = 0;
        Sscanf(name, "BBS_usable_%d_%d", &column, &row);
        int mode = PLNIconDataTable[column * 10 + row].mMode;
        bool usable;
        if (mode == 2) {
            int type = 0x12;
            do {
                usable = KFTTarget::HasPlanType(type, m_object);
                type++;
            } while (!usable && type <= 0x19);
        } else {
            usable = KFTTarget::HasPlanType(mode, m_object);
        }
        if (usable)
            strcpy(value, sTrue);
        else
            strcpy(value, sFalse);
    } else if (UIObjectBase::varcmp("BBS_horiz", name)) {
        strcpy(value, sTrue);
    } else if (UIObjectBase::varcmp("BBS_noTitle", name)) {
        strcpy(value, sFalse);
    } else if (UIObjectBase::varcmp("BBS_OpenAsChild", name)) {
        strcpy(value, sTrue);
    }
    strlen(value);
    return (int)value;
}
