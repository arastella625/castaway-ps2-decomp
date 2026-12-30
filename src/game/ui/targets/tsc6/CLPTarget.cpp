#include "game/ui/targets/tsc6/CLPTarget.h"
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
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/tsc6/KFTTarget.h"

// Arrays, not literals, so that strcpy is called (see TIRTarget.cpp). The game's copies are
// shared across the unity file: 0x4D4990, 0x4D49A0 and 0x4D49B8.
static const char sLoaded[] = "loaded";
static const char sTrue[] = "1";
static const char sFalse[] = "0";

#ifdef NON_MATCHING
// 5 of 147 words differ: the table's address plus the index. The game adds the index to the
// address and keeps the result in its register; ours adds the other way round, and the shift
// and the address of CLPLastIndex swap registers. Tried 25 spellings: index, pointer, reference,
// struct copy, a pointer that is added to, helpers taking the table or the index.
// A click opens the crafting screen on that kind of clothing.
void CLPTarget::SetVariable(const char *name, const char *value)
{
    if (varcmp("BBS_Hit", name)) {
        if (!mChild) {
            CLPLastIndex = mSelection;
            u32 kind = (CLPIconDataTable + mSelection)->field_0xc;
            mClosing = 0;
            switch (kind) {
            case 0:
                mChild = new KFTTarget(0x12, this);
                break;
            case 1:
                mChild = new KFTTarget(0x14, this);
                break;
            case 2:
                mChild = new KFTTarget(0x15, this);
                break;
            case 3:
                mChild = new KFTTarget(0x16, this);
                break;
            case 4:
                mChild = new KFTTarget(0x17, this);
                break;
            case 5:
                mChild = new KFTTarget(0x18, this);
                break;
            case 6:
                mChild = new KFTTarget(0x19, this);
                break;
            case 7:
            default:
                UIAUDIO::Instance()->PlaySound(0x3804219F);
                break;
            }
        }
    } else if (varcmp("BBS_Cancel", name)) {
        if ((u32)_gd.field_0xbc > 1) {
            cXObject::overrideDialogReturnCode = 0;
            H2DTarget::ReleasePause(false);
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
        } else {
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2c);
        }
    } else if (varcmp("tsc5_catalog_sections_re", name)) {
    } else if (varcmp("BBS_Hilite", name)) {
        int section = 0;
        int item = 0;
        Sscanf(value, "%d_%d", &section, &item);
        mSelection = item;
        CLPLastIndex = item;
    } else if (varcmp("KFTNotifyComplete", name)) {
        Sscanf(value, "%d", &mClosing);
        mClosing = mClosing + 1;
    }
}
#endif

// The grid's layout for the movie. PS2 drops the Wii's grid reset after BBS_iniSelect.
int CLPTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x80);
    memset(value, 0, 0x80);
    if (UIObjectBase::varcmp("BBS_exists", name))
        strcpy(value, sLoaded);
    else if (UIObjectBase::varcmp("BBS_config", name))
        Sprintf(value, "%d", 7);
    else if (UIObjectBase::varcmp("BBS_iniSelect", name))
        Sprintf(value, "%d_%02d", 0, mSelection);
    else if (UIObjectBase::varcmp("BBS_horiz", name))
        strcpy(value, sTrue);
    else if (UIObjectBase::varcmp("BBS_noTitle", name))
        strcpy(value, sTrue);
    else if (UIObjectBase::varcmp("BBS_OpenAsChild", name))
        strcpy(value, sFalse);
    strlen(value);
    return (int)value;
}

CLPTarget::CLPTarget()
    : mFilter(0), mChild(0), mClosing(0)
{
    mSelection = CLPLastIndex;
    UI_OBJECT_FUNCTORS(CLPTarget);
    mBankName = "CLPTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("CLP_ItemCount");
    InstallGetVariableCommand("CLP_SelectedCell");
    InstallSetVariableCommand("tsc5_catalog_sections_ready");
    InstallSetVariableCommand("BBS_Hilite");
    InstallSetVariableCommand("BBS_Hit");
    InstallSetVariableCommand("BBS_Cancel");
    InstallGetVariableCommand("BBS_exists");
    InstallGetVariableCommand("BBS_iniSelect");
    InstallGetVariableCommand("BBS_config");
    InstallGetVariableCommand("BBS_horiz");
    InstallGetVariableCommand("BBS_noTitle");
    InstallGetLocalizableCommand("BBS_title");
    InstallGetLocalizableCommand("BBS_section0");
    InstallGetLocalizableCommand("BBS_item");
    Install2DObject("BBS_titleIcn", 0xF22615A1, 0);
    InstallAudio("BBS_SndShow", 0x4C1C1203);
    InstallAudio("BBS_SndHide", 0xA9FA57FC);
    InstallAudio("BBS_SndBrowse", 0x0064AC15);
    InstallAudio("BBS_SndHit", 0x374BDCEA);
    InstallAudio("BBS_SndCancel", 0x2AAFF358);
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    mFilter = pushAptButtonFilterALL("CLPTarget");
    for (int i = 0; i < 7; i++)
        Install2DObject(CLPIconDataTable[i].mSubtitle, CLPIconDataTable[i].mIcon, 0);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x30);
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "CLPTarget::CLPTarget");
}

// The picker's titles from the PDA strings; the item title follows the selection. An unknown
// name gives no string at all.
// The base's tables go first here, then the screen (0x30), the filter and the cursor.
CLPTarget::~CLPTarget()
{
    UIObjectBaseClean();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x30);
    UIObjectBase::popAptButtonFilter(mFilter);
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "CLPTarget::~CLPTarget");
}

int CLPTarget::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    memset(text, 0, sizeof(text));
    if (UIObjectBase::varcmp("BBS_title", name)) {
        ewcscpy(text, _globals.GetPDAString("header_clothing_plan"));
    } else if (UIObjectBase::varcmp("BBS_item", name)) {
        ewcscpy(text, _globals.GetPDAString(CLPIconDataTable[mSelection].mTitle));
    } else if (UIObjectBase::varcmp("BBS_section0", name)) {
        ewcscpy(text, _globals.GetPDAString("header_clothing_plan"));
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

// Wii first moves the WiiMote cursor; PS2 has no pointer. When the picker has closed: delete
// the child, and on an accept in mode 1 or 2 answer the waiting tree with 1, release the
// pause and request flow state 10. Wii's SetOverrideDialogReturnCode is inlined here.
void CLPTarget::Update()
{
    if (mClosing) {
        delete mChild;
        mChild = 0;
        if (_gd.field_0xbc == 1 || _gd.field_0xbc == 2) {
            if (mClosing == 1) {
                cXObject::overrideDialogReturnCode = 1;
                H2DTarget::ReleasePause(false);
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
            }
        }
        mClosing = 0;
    }
}

// Wii's name: the movie is ready once its screen has left the screen manager's list.
bool CLPTarget::FlashScreenReady()
{
    return _globals.mScreenManager->IsScreenManaged((UIScreenID)0x30) == 0;
}

void CLPTarget::SetVariable(const char *name, const char *value)
{
    if (UIObjectBase::varcmp("BBS_Hit", name)) {
        if (mChild)
            return;
        CLPLastIndex = mSelection;
        mClosing = 0;
        switch (CLPIconDataTable[mSelection].field_0xc) {
        case 0:
            mChild = new KFTTarget(18, this);
            break;
        case 1:
            mChild = new KFTTarget(20, this);
            break;
        case 2:
            mChild = new KFTTarget(21, this);
            break;
        case 3:
            mChild = new KFTTarget(22, this);
            break;
        case 4:
            mChild = new KFTTarget(23, this);
            break;
        case 5:
            mChild = new KFTTarget(24, this);
            break;
        case 6:
            mChild = new KFTTarget(25, this);
            break;
        case 7:
        default:
            UIAUDIO::Instance()->PlaySound(0x3804219f);
            break;
        }
    } else if (UIObjectBase::varcmp("BBS_Cancel", name)) {
        if (_gd.field_0xbc == 0 || _gd.field_0xbc == 1) {
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2c);
        } else {
            cXObject::overrideDialogReturnCode = 0;
            H2DTarget::ReleasePause(false);
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
        }
    } else if (UIObjectBase::varcmp("tsc5_catalog_sections_ready", name)) {
    } else if (UIObjectBase::varcmp("BBS_Hilite", name)) {
        int column = 0;
        int row = 0;
        Sscanf(value, "%d_%d", &column, &row);
        mSelection = row;
        CLPLastIndex = row;
    } else if (UIObjectBase::varcmp("KFTNotifyComplete", name)) {
        Sscanf(value, "%d", &mClosing);
        mClosing++;
    }
}
