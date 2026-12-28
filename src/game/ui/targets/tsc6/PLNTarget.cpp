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
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/targets/tsc6/KFTTarget.h"
#include "game/simulator/core/Plan.h"

// As CLPTarget's: arrays, not literals, so that strcpy is called.
static const char sLoaded[] = "loaded";
static const char sTrue[] = "1";
static const char sFalse[] = "0";

// Wii: KFTTarget::HasPlanType. PS2 inlines it.
static inline bool HasPlanType(int mode, int object)
{
    return PlanManager::GetInstance()->GetPlan(mode, 0, object) != 0;
}

// The grid's layout for the movie: two sections, the second from entry 10 on.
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
        int section = 0;
        int item = 0;
        Sscanf(name, "BBS_usable_%d_%d", &section, &item);
        // Mode 2 is all the clothing.
        bool has;
        int mode = PLNIconDataTable[section * 10 + item].mMode;
        if (mode == 2) {
            mode = 0x12;
            do {
                has = false;
                if (HasPlanType(mode, m_object))
                    has = true;
                mode++;
            } while (!has && mode < 0x1a);
        } else {
            has = HasPlanType(mode, m_object);
        }
        if (has)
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

#ifdef NON_MATCHING
// 2 of 203 words differ: the same addition as in CLPTarget::SetVariable, whose spellings were
// all tried here too. A pointer that has the index added to it gives the game's operand order,
// but swaps the pointer's and the index's registers (6 words).
// A click opens the crafting screen on that kind of plan; entry 1 is a flow state of its own.
void PLNTarget::SetVariable(const char *name, const char *value)
{
    if (varcmp("BBS_Hit", name)) {
        if (!mChild) {
            PLNLastIndex = mSelection;
            u32 kind = (PLNIconDataTable + mSelection)->field_0x10;
            mClosing = 0;
            switch (kind) {
            case 0:
                mChild = new KFTTarget(0x4, this);
                break;
            case 1:
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2d);
                break;
            case 2:
                mChild = new KFTTarget(0x3, this);
                break;
            case 3:
                mChild = new KFTTarget(0x6, this);
                break;
            case 4:
                mChild = new KFTTarget(0x7, this);
                break;
            case 5:
                mChild = new KFTTarget(0x8, this);
                break;
            case 6:
                mChild = new KFTTarget(0x9, this);
                break;
            case 7:
                mChild = new KFTTarget(0xa, this);
                break;
            case 8:
                mChild = new KFTTarget(0xb, this);
                break;
            case 9:
                mChild = new KFTTarget(0xc, this);
                break;
            case 10:
                mChild = new KFTTarget(0xd, this);
                break;
            case 11:
                mChild = new KFTTarget(0xe, this);
                break;
            case 13:
                mChild = new KFTTarget(0xf, this);
                break;
            case 12:
                mChild = new KFTTarget(0x11, this);
                break;
            case 14:
                mChild = new KFTTarget(0x10, this);
                break;
            case 15:
            default:
                UIAUDIO::Instance()->PlaySound(0x3804219F);
                break;
            }
            if (mChild)
                CURTarget::Instance()->AddVisibilityRef(mCursorRef, "PLNTarget::SetVariable");
        }
    } else if (varcmp("BBS_Cancel", name)) {
        if (_gd.field_0xbc == 1) {
            cXObject::overrideDialogReturnCode = 0;
            H2DTarget::ReleasePause(false);
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
        } else {
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1a);
        }
    } else if (varcmp("tsc5_catalog_sections_re", name)) {
    } else if (varcmp("BBS_Hilite", name)) {
        int section = 0;
        int item = 0;
        Sscanf(value, "%d_%d", &section, &item);
        if (section == 0)
            mSelection = item;
        else
            mSelection = item + 10;
        PLNLastIndex = mSelection;
    } else if (varcmp("KFTNotifyComplete", name)) {
        Sscanf(value, "%d", &mClosing);
        mClosing = mClosing + 1;
    }
}
#endif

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
