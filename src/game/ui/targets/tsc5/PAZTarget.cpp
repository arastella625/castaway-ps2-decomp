#include "game/ui/targets/tsc5/PAZTarget.h"
#include "game/ui/targets/tsc6/PLNTarget.h"
#include "engine/graphics/ERShader.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/EHouse.h"
#include "game/GameData.h"
#include "game/UIDB.h"
#include "game/animation/SAnimator2.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// Wii also turns off the Apt viewer's analog-only navigation here; PS2 doesn't.
PAZTarget::~PAZTarget()
{
    sInitialSelectedItem_Root = mSelectedItem;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x33);
    UIObjectBaseClean();
    popAptButtonFilter(mFilter);
    mFilter = 0;
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "PAZTarget::~PAZTarget");
}

static const char sEmpty[] = "";
static const char sLoaded[] = "loaded";
static const char sZero[] = "0";
static const char sOne[] = "1";
static const char sComma[] = ",";
static const u16 sSpace[] = { ' ', 0 };

// Most entries refuse, with a sound, while the Sim is about to die or there is none.
void PAZTarget::SetVariable(const char *name, const char *value)
{
    if (varcmp("PAZ_SetCurrTab", name)) {
        Sscanf(value, "%d", &mSelectedItem);
        mSelectedItem = mSelectedItem % 9u;
    } else if (varcmp("PAZ_TabSelected", name)) {
        const Item *item = &mItems[mSelectedItem];
        switch (item->mAction) {
        case 0:
            if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.field_0x4c4) {
                UIAUDIO::Instance()->PlaySound(0x3804219f);
                AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xa);
            } else {
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2c);
            }
            break;
        case 1:
            if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.field_0x4c4) {
                UIAUDIO::Instance()->PlaySound(0x3804219f);
                AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xa);
            } else {
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xe);
            }
            break;
        case 2:
            if (UISimulatorSupport::IsDeathImminentOrNoSim()) {
                UIAUDIO::Instance()->PlaySound(0x3804219f);
                AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xa);
            } else {
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x26);
            }
            break;
        case 3:
            if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.field_0x4c4) {
                UIAUDIO::Instance()->PlaySound(0x3804219f);
                AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xa);
            } else {
                UIDB::UIDBSetInt("INV_LotNumber", _globals.mHouse->GetLotNum());
                cXPerson *person = _globals.mPlayerPerson;
                int id = 0;
                if (person)
                    id = person->GetNeighborID();
                UIDB::UIDBSetInt("CAS_neighborID", id);
                _gd.mG2DShown = true;
                AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x29);
            }
            break;
        case 4:
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x27);
            break;
        case 6:
            if (UISimulatorSupport::IsDeathImminentOrNoSim()) {
                UIAUDIO::Instance()->PlaySound(0x3804219f);
                AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xa);
            } else {
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2e);
            }
            break;
        case 5:
            if (UISimulatorSupport::IsDeathImminentOrNoSim()) {
                UIAUDIO::Instance()->PlaySound(0x3804219f);
                AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xa);
            } else {
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2f);
            }
            break;
        case 7:
            if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.field_0x4c4) {
                UIAUDIO::Instance()->PlaySound(0x3804219f);
                AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
                StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xa);
            } else {
                AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
                UIDB::UIDBSetInt("CAS_mode", 1);
                UIDB::UIDBSetInt("CAS_lotnumber", _globals.mHouse->GetLotNum());
                UIDB::UIDBSetInt("CAS_CurrentGameTime", GetSimulator()->GetCurrentGameTime().GetSecondsSinceEpoch());
                cXPerson *person = _globals.mPlayerPerson;
                if (person) {
                    int id = person->GetNeighborID();
                    UIDB::UIDBSetInt("CAS_neighborID", id);
                    UIDB::UIDBSetInt("PlayerNumber", 1);
                    _gd.SetInitialSimSelection(id);
                    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x8);
                }
            }
            break;
        case 8:
            AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x28);
            break;
        case 9:
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x2b);
            break;
        case 10:
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0x1c);
            break;
        }
    } else if (varcmp("PAZ_Cancel", name)) {
        const Item *item = &mItems[mSelectedItem];
        if (item->mCancelAction == 12) {
            AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
            StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)0xa);
        }
    } else if (varcmp("PAZ_TabsReady", name)) {
    }
}

int PAZTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("PAZ_GetTabCount", name)) {
        Sprintf(result, "%d", 9);
    } else if (varcmp("PAZ_GetTabIndex", name)) {
        Sprintf(result, "%d", mSelectedItem);
    } else if (varcmp("PAZ_GetBuildBuyStatus", name)) {
        bool enabled = true;
        if (GetObjectModule() && GetObjectModule()->mModeBlockers.size() != 0) {
            enabled = false;
        } else {
            bool social = false;
            if (_globals.IsPlayerInSocialMode(0) || _globals.IsPlayerInSocialMode(1))
                social = true;
            if (social)
                enabled = false;
        }
        strcpy(result, enabled ? sOne : sZero);
    } else if (varcmp("PAZ_GetProgressStatus", name)) {
        strcpy(result, sZero);
    } else if (varcmp("PAZ_GetGameStatus", name)) {
        strcpy(result, sOne);
    } else if (varcmp("PAZ_BuildOnLotMode", name)) {
        strcpy(result, sZero);
    } else if (varcmp("PAZ_HideOnCancel", name)) {
        strcpy(result, sOne);
    } else if (varcmp("PAZ_On_Plaza", name)) {
        strcpy(result, sZero);
    } else if (varcmp("PAZ_LaunchFromLiveMode", name)) {
        strcpy(result, field_0x98 ? sOne : sZero);
    } else if (varcmp("PAZ_exists", name)) {
        mMovieExists = true;
        strcpy(result, sLoaded);
    } else if (varcmp("PAZ_iconState", name)) {
        strcpy(result, sEmpty);
        int count = 9;
        for (int i = 0; i < count; i++) {
            bool enabled = true;
            switch (sRootItems[i].mAction) {
            case 5:
                enabled = false;
                for (int book = 0; book < 6; book++) {
                    if (UISimulatorSupport::IsBookUnlocked(book)) {
                        enabled = true;
                        break;
                    }
                }
                break;
            case 7:
                if (_globals.mPlayerPerson) {
                    if (_globals.mPlayerPerson->GetPersonData(2)) {
                        enabled = false;
                    } else if (_globals.mPlayerPerson->mESimPerson &&
                               ((ESim *)_globals.mPlayerPerson->mESimPerson)->GetIsChangingOutfit()) {
                        enabled = false;
                    } else if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.field_0x4c4) {
                        enabled = false;
                    }
                } else {
                    enabled = false;
                }
                break;
            case 0:
            case 1:
            case 3:
                if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.field_0x4c4)
                    enabled = false;
                break;
            case 2:
            case 6:
                if (UISimulatorSupport::IsDeathImminentOrNoSim())
                    enabled = false;
                break;
            case 4:
            case 8:
                break;
            }
            strcat(result, enabled ? sOne : sZero);
            if (i < count - 1)
                strcat(result, sComma);
        }
    }
    strlen(result);
    return (int)result;
}

int PAZTarget::GetLocalizable(const char *name)
{
    u16 text[0x2000];
    memset(text, 0, sizeof(text));
    if (varcmp("PAZ_TabName", name)) {
        const Item *item = &mItems[mSelectedItem];
        if (item->mTitle)
            ewcscpy(text, _globals.GetPDAString(item->mTitle));
    } else if (varcmp("PAZ_sim_name", name)) {
        if (_globals.mPlayerPerson && _globals.mPlayerPerson->GetSelector()) {
            BString2 fullName(_globals.mPlayerPerson->GetSelector()->GetUserName(), 0, 0xFFFFFFFFUL);
            BString2 lastName(_globals.mPlayerPerson->GetSelector()->GetUserLastName(), 0, 0xFFFFFFFFUL);
            fullName += sSpace;
            fullName += lastName;
            ewcscpy(text, fullName.c_str());
        }
    } else if (varcmp("PAZ_money", name)) {
        makeMoneyString(GetSimulatorFunds(), text, false);
    } else if (varcmp("PAZ_pet_points", name)) {
        makeMoneyString(GetSimPetPoints(), text, false);
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    if (!result)
        return 0;
    ewcscpy(result, text);
    return (int)result;
}

// Wii's name: the movie is ready once its screen has left the screen manager's list.
bool PAZTarget::FlashScreenReady()
{
    return _globals.mScreenManager->IsScreenManaged((UIScreenID)0x33) == 0;
}

PAZTarget::PAZTarget(bool fromLiveMode) : mMovieExists(false), mFilter(0), field_0x98(fromLiveMode)
{
    UI_OBJECT_FUNCTORS(PAZTarget);
    mBankName = "PAZTarget";
    UIObjectBaseInit();
    UISimulatorSupport::ClearActionMenu();
    PLNTarget::m_object = 0;
    mItems = sRootItems;
    mSelectedItem = sInitialSelectedItem_Root;
    InstallAudio("PAZ_SndOpen", 0x649E20F6);
    InstallAudio("PAZ_SndClose", 0xA9FA57FC);
    InstallAudio("PAZ_SndBrowse", 0x64AC15);
    InstallAudio("PAZ_SndError", 0x6E2778B7);
    InstallAudio("PAZ_SndSelect", 0x374BDCEA);
    InstallAudio("PAZ_SndCancel", 0x76D81C2A);
    InstallGetVariableCommand("PAZ_exists");
    InstallGetVariableCommand("PAZ_GetTabCount");
    InstallGetVariableCommand("PAZ_GetTabIndex");
    InstallGetVariableCommand("PAZ_GetBuildBuyStatus");
    InstallGetVariableCommand("PAZ_GetProgressStatus");
    InstallGetVariableCommand("PAZ_iconState");
    InstallGetVariableCommand("PAZ_GetGameStatus");
    InstallGetVariableCommand("PAZ_BuildOnLotMode");
    InstallGetVariableCommand("PAZ_On_Plaza");
    InstallGetVariableCommand("PAZ_LaunchFromLiveMode");
    InstallGetVariableCommand("PAZ_HideOnCancel");
    InstallSetVariableCommand("PAZ_TabsReady");
    InstallSetVariableCommand("PAZ_SetCurrTab");
    InstallSetVariableCommand("PAZ_TabSelected");
    InstallSetVariableCommand("PAZ_Cancel");
    InstallGetLocalizableCommand("PAZ_TabName");
    InstallGetLocalizableCommand("PAZ_sim_name");
    InstallGetLocalizableCommand("PAZ_money");
    InstallGetLocalizableCommand("PAZ_pet_points");
    for (int i = 0; i < 9; i++)
        Install2DObject(sRootItems[i].mShaderName, sRootItems[i].mShader, 0);
    ERShader *shader = 0;
    if (_globals.mPlayerPerson && _globals.mPlayerPerson->GetSelector()) {
        _globals.mPlayerPerson->GetSelector()->GetThumbnail(&shader);
        Install2DObject("PAZ_sim", shader, 0);
        shader->DelRef();
    } else {
        Install2DObject("PAZ_sim", 0x9F93FF74, 0);
    }
    Install2DObject("PAZ_icon", 0x656D5C79, 0);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x33);
    mFilter = pushAptButtonFilterALL("PauseMenu");
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "PAZTarget::PAZTarget");
    AptViewer_CallFunction("showBlackPoly", 0, 0, 0, 0);
    _gd.field_0xbc = 0;
}
