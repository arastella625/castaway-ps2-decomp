#define CTILEPT_DECLARE_ONLY
#include "game/ui/targets/tsc6/KFTTarget.h"
#include "common/StringFunctions.h"
#include "base/core/ewcs.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/AptViewer.h"
#include "game/EMemoryMeterWin.h"
#include "game/GameData.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Plan.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/CameraManager.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/HutPlaceManipulator.h"
#include "game/interactor/PlaceManipulator.h"
#include "game/ui/targets/s2c/BBHTarget.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc6/PLNTarget.h"

// PS2 drops the Wii's controller cursor tracking.
void KFTTarget::Update()
{
    mInteractorManager.Update();
    mFireMarshall.LaunchWarnings();
}

int KFTTarget::end_dialog(bool accepted)
{
    if (_gd.field_0xbc == 3) {
        // As KBXTarget::EndDialog: a 64-bit code set to 1 over a 0 gives the game's movz.
        long code = 0;
        if (accepted)
            code = 1;
        cXObject::overrideDialogReturnCode = code;
    }
    mNotifyTarget->SetVariable("KFTNotifyComplete", accepted ? "0" : "1");
    return 1;
}

// The reverse of the Wii, which shows the pointer with the screen: PS2 has no pointer, so the
// screen takes the cursor's visibility reference while it shows and returns it when hidden.
void KFTTarget::VisibilityCallFunction(bool visible)
{
    if (visible) {
        UpdatedSelectedItemInfo();
        CURTarget::Instance()->DelVisibilityRef(mCursorRef, "KFTTarget::VisibilityCallFunction Show");
        UIObjectBase::AptViewer_CallFunction("kftShow", 0, 0, 0, 0);
    } else {
        mInteractorManager.Initialize();
        CURTarget::Instance()->AddVisibilityRef(mCursorRef, "KFTTarget::VisibilityCallFunction Hide");
        UIObjectBase::AptViewer_CallFunction("kftHide", 0, 0, 0, 0);
    }
}

// The indices of the records whose requirements are not met, as "07," for each, for the movie.
char *KFTTarget::GetUnavailableList()
{
    int size = mRecords.size() * 5 + 1;
    char *list = (char *)SimsAptMalloc(size);
    memset(list, 0, size);
    char *end = list;
    for (int i = 0; i < (int)mRecords.size(); i++) {
        if (mRecords[i] != 0 && !IsCraftingRequirementsMet(mRecords[i])) {
            Sprintf(end, "%2.2d,", i);
            end += strlen(end);
        }
    }
    return list;
}

// Wii's body: every ingredient in hand (unless the cheat ignores them) and every tool owned.
int KFTTarget::IsCraftingRequirementsMet(KFTRecord *record)
{
    if (record) {
        int met = 1;
        int i = 0;
        do {
            if (record->mResources[i] && !PlanManager::GetInstance()->IgnoringRequirements()
                && record->mResources[i]->mHave < record->mResources[i]->mNeed)
                met = 0;
            i++;
        } while (met && i < 5);
        i = 0;
        do {
            if (record->mRequirements[i] && !record->mRequirements[i]->mMet)
                met = 0;
            i++;
        } while (met && i < 3);
        return met;
    }
    return 0;
}

KFTTarget::~KFTTarget()
{
    m_lastIndex = mIndex;
    H2DTarget::ReleasePause(false);
    _gd.mBuildBuyMode = 0;
    DeleteAllRecords();
    mFireMarshall.EnforceFireCode();
    UIObjectBaseClean();
    RestoreCamera();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x48);
    UIObjectBase::popAptButtonFilter(mFilter);
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "KFTTarget::~KFTTarget");
    InteractorModule::BlueprintInteractor::BlueprintNotifyQuittingBuildbuy();
}

void KFTTarget::SetVariable(const char *name, const char *value)
{
    if (varcmp("KFT_Accept", name)) {
        KFTRecord *record = GetCurrentItem();
        if (record) {
            bool error = true;
            if (IsCraftingRequirementsMet(record)) {
                m_planCrafted = record->mPlanID;
                error = false;
                if ((IsCraftingBenchType(mBench) || record->mPlanType != 1) && record->mPlanType != 5) {
                    PlanManager::GetInstance()->GetPlanByID(m_planCrafted)->ChargeTheSimForThePlan();
                    UIAUDIO::Instance()->PlaySound(0xD0776A23);
                    end_dialog(true);
                } else {
                    bool fits = true;
                    if (record->mPlanType == 5) {
                        bool found = false;
                        for (int i = 0; i < 39 && !found; i++) {
                            if (HutDataTable[i].mPlanID == record->mPlanID) {
                                fits = GetMemoryMeterWin(&_gd)->TestPlacementCostOK(
                                    HutDataTable[i].field_0x10, HutDataTable[i].field_0x14,
                                    HutDataTable[i].field_0xc);
                                found = true;
                            }
                        }
                    }
                    if (mFireMarshall.AllowPlacement() && fits)
                        VisibilityCallFunction(false);
                    else
                        error = true;
                }
            }
            if (error)
                UIAUDIO::Instance()->PlaySound(0x3804219F);
            else
                UIAUDIO::Instance()->PlaySound(0xD0776A23);
        }
    } else if (varcmp("KFT_Cancel", name)) {
        end_dialog(false);
    } else if (varcmp("KFT_Pause", name)) {
    } else if (varcmp("KFT_ShowCallback", name)) {
    } else if (varcmp("KFT_HideCallback", name)) {
        _gd.mBuildBuyMode = 1;
        bool hut = false;
        for (int i = 0; i < 39 && !hut; i++) {
            if (HutDataTable[i].mPlanID == GetCurrentItem()->mPlanID)
                hut = true;
        }
        int mode = hut ? 1 : 0;
        mInteractorManager.EnterToolMode(this, GetCurrentItem(), mode);
    } else if (varcmp("KFT_Hi", name)) {
        int index = 0;
        Sscanf(value, "%d", &index);
        if (index < (int)mRecords.size()) {
            mIndex = index;
            UpdatedSelectedItemInfo();
            m_lastIndex = mIndex;
        }
    } else if (varcmp("KFT_ScrollCB", name)) {
    } else if (varcmp("KFT_ShadMax", name)) {
        int max = 0;
        Sscanf(value, "%d", &max);
    } else if (varcmp("KFT_ShadToItem", name)) {
        int slot;
        int item;
        KFTRecord *record = 0;
        Sscanf(value, "%d,%d", &slot, &item);
        if (item >= 0 && item < (int)mRecords.size())
            record = mRecords[item];
        if (slot < 20) {
            if (item >= 0 && record && record->mSmallShader)
                Install2DObject(mItemNames.GetString(slot), record->mSmallShader, 0);
            else
                Install2DObject(mItemNames.GetString(slot), get_blank_shader_id(), 0);
        }
    }
}

static const char sLoaded[] = "loaded";
static const char sOne[] = "1";
static const char sZero[] = "0";
static const char sTwo[] = "2";

int KFTTarget::GetVariable(const char *name)
{
    bool measure = true;
    char *result = (char *)SimsAptMalloc(0x400);
    memset(result, 0, 0x400);
    if (varcmp("KFT_exists", name)) {
        strcpy(result, sLoaded);
    } else if (strncmp("KFT_ResourceColor", name, 17) == 0) {
        int index = 0;
        Sscanf(name, "KFT_ResourceColor%d", &index);
        KFTRecord *record = GetCurrentItem();
        if (record && record->mResources[index])
            strcpy(result, record->mResources[index]->mHave >= record->mResources[index]->mNeed ? sOne : sZero);
        else
            strcpy(result, sTwo);
    } else if (strncmp("KFT_PTSColor", name, 12) == 0) {
        int index = 0;
        Sscanf(name, "KFT_PTSColor%d", &index);
        KFTRecord *record = GetCurrentItem();
        if (record && record->mRequirements[index])
            strcpy(result, record->mRequirements[index]->mMet ? sOne : sZero);
        else
            strcpy(result, sTwo);
    } else if (varcmp("KFT_SelectedCell", name)) {
        char text[32];
        Sprintf(text, "%d", mIndex);
        strcpy(result, text);
    } else if (varcmp("KFT_ResourceBoxCount", name)) {
        int count = 0;
        KFTRecord *record = GetCurrentItem();
        if (record) {
            for (int i = 0; i < 5; i++) {
                if (record->mResources[i])
                    count++;
            }
        }
        Sprintf(result, "%d", count);
    } else if (varcmp("KFT_MotiveBoxCount", name)) {
        int count = 0;
        KFTRecord *record = GetCurrentItem();
        if (record) {
            for (int i = 0; i < 3; i++) {
                if (record && record->mMotives[i] >= 0)
                    count++;
            }
        }
        Sprintf(result, "%d", count);
    } else if (varcmp("KFT_EnableBuildCallout", name)) {
        int met = 0;
        KFTRecord *record = GetCurrentItem();
        if (record)
            met = IsCraftingRequirementsMet(record);
        strcpy(result, met ? sOne : sZero);
    } else if (varcmp("KFT_TotInv", name)) {
        Sprintf(result, "%d", mRecords.size());
    } else if (varcmp("KFT_NewInv", name)) {
        char text[32];
        for (int i = 0; i < (int)mRecords.size(); i++) {
            if (mRecords[i]->mNew) {
                Sprintf(text, "%d,", i);
                strcat(result, text);
            }
        }
    } else if (varcmp("KFT_UnavInv", name)) {
        char *list = GetUnavailableList();
        if (list) {
            SimsAptFreeFunc(result);
            measure = false;
            result = list;
        }
    } else if (varcmp("KFT_Circle", name)) {
        EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        if (controller->GetCmdDown(0xA, mFilter))
            strcpy(result, sOne);
        else
            strcpy(result, sZero);
    } else if (varcmp("KFT_Display3D", name)) {
        strcpy(result, sZero);
    }
    if (measure)
        strlen(result);
    return (int)result;
}

int KFTTarget::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    memset(text, 0, sizeof(text));
    if (varcmp("KFT_ScreenTitle", name)) {
        ewcscpy(text, _globals.GetPDAString("header_crafting"));
        int i = 0;
        int found = 0;
        do {
            if (PLNTarget::PLNIconDataTable[i].mMode == mMode) {
                ewcscat(text, (const u16 *)" \0-\0 \0");
                ewcscat(text, _globals.GetPDAString(PLNTarget::PLNIconDataTable[i].mTitle));
                found = 1;
            }
            i++;
        } while (!found && i < 15);
    } else if (varcmp("KFT_PlanName", name)) {
        KFTRecord *record = GetCurrentItem();
        if (record)
            ewcscpy(text, record->mName.c_str());
    } else if (varcmp("KFT_PlanDescription", name)) {
        KFTRecord *record = GetCurrentItem();
        if (record)
            ewcscpy(text, record->mDescription.c_str());
    } else if (strncmp("KFT_ResourceName", name, 16) == 0) {
        int index = 0;
        Sscanf(name, "KFT_ResourceName%d", &index);
        KFTRecord *record = GetCurrentItem();
        if (record && record->mResources[index])
            ewcscpy(text, record->mResources[index]->mName.c_str());
    } else if (strncmp("KFT_ResourceValue", name, 17) == 0) {
        int index = 0;
        Sscanf(name, "KFT_ResourceValue%d", &index);
        KFTRecord *record = GetCurrentItem();
        if (record && record->mResources[index]) {
            char digits[32];
            int have = record->mResources[index]->mHave;
            int need = record->mResources[index]->mNeed;
            BString2 string;
            Sprintf(digits, "%d", have);
            string.assignDebug(digits);
            ewcscat(text, string.c_str());
            ewcscat(text, (const u16 *)"/\0");
            Sprintf(digits, "%d", need);
            string.assignDebug(digits);
            ewcscat(text, string.c_str());
        }
    } else if (strncmp("KFT_PTSName", name, 11) == 0) {
        int index = 0;
        Sscanf(name, "KFT_PTSName%d", &index);
        KFTRecord *record = GetCurrentItem();
        if (record && record->mRequirements[index])
            ewcscpy(text, record->mRequirements[index]->mName.c_str());
    } else if (strncmp("KFT_MotiveValue", name, 15) == 0) {
        int index = 0;
        Sscanf(name, "KFT_MotiveValue%d", &index);
        KFTRecord *record = GetCurrentItem();
        if (record && record->mMotives[index] != -1)
            ewcscpy(text, record->mMotiveValues[index].c_str());
    } else {
        return 0;
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * 2);
    ewcscpy(result, text);
    return (int)result;
}

KFTResourceRecord::~KFTResourceRecord()
{
}

KFTPlaceToolSkillRecord::~KFTPlaceToolSkillRecord()
{
}

KFTRecord::~KFTRecord()
{
}

void KFTTarget::DeleteAllRecords()
{
    KFTRecord **next;
    for (KFTRecord **it = mRecords.begin(); it != mRecords.end(); it = next) {
        KFTRecord *record = *it;
        next = it + 1;
        for (int i = 0; i < 5; i++) {
            if (record->mResources[i]) {
                delete record->mResources[i];
                record->mResources[i] = 0;
            }
        }
        for (int i = 0; i < 3; i++) {
            if (record->mRequirements[i]) {
                delete record->mRequirements[i];
                record->mRequirements[i] = 0;
            }
        }
        delete record;
    }
    mRecords.clear();
}

void KFTTarget::BlankAllGridItemShaders()
{
    u32 blank = get_blank_shader_id();
    int i;
    for (i = 0; i < 5; i++)
        Install2DObject(mResourceIconNames.GetString(i), blank, 0);
    for (i = 0; i < 3; i++)
        Install2DObject(mPTSIconNames.GetString(i), blank, 0);
    for (i = 0; i < 3; i++)
        Install2DObject(mMotiveIconNames.GetString(i), blank, 0);
}

// Every plan of the mode's filter that is unlocked. A bench's screen asks for filter 0 and the
// bench, so it lists what is made there.
void KFTTarget::PopulateRecordsForMode(int mode)
{
    mRecords.clear();
    if (IsCraftingBenchType(mode)) {
        mBench = mode;
        mode = 0;
    }
    PlanManager *manager = PlanManager::GetInstance();
    for (const Plan *plan = manager->GetPlan(mode, 0, mBench); plan != 0;
         plan = manager->GetPlan(mode, plan, mBench)) {
        if (manager->IsPlanUnlocked(plan->mID))
            AddRecord(plan);
    }
}

KFTRecord *KFTTarget::GetCurrentItem()
{
    if (mIndex >= 0 && mIndex < (int)mRecords.size())
        return mRecords[mIndex];
    return 0;
}

int KFTTarget::IsClothingType(int mode)
{
    return mode >= 0x12 && mode <= 0x19;
}

int KFTTarget::IsCraftingBenchType(int mode)
{
    return mode >= 0x1a && mode <= 0x21;
}

KFTInteractorManager::KFTInteractorManager() : mRecord(0), mBBH(0), mExitTimer(0.0f)
{
}

KFTInteractorManager::~KFTInteractorManager()
{
    delete mBBH;
    mBBH = 0;
}

void KFTInteractorManager::EnterToolMode(KFTTarget *target, KFTRecord *record, int mode)
{
    mTarget = target;
    mRecord = record;
    mBBH->ShowBuildBuyHUD();
    mTarget->EnterToolMode();
    if (mode == 1)
        EnterHutPlacementMode(record->mPlanID);
    else
        EnterPlaceMode();
}

inline void KFTTarget::ExitBBHMode(bool placed)
{
    if (placed) {
        PlanManager::GetInstance()->GetPlanByID(m_planCrafted)->ChargeTheSimForThePlan();
        DeleteAllRecords();
        PopulateRecordsForMode(mMode);
    }
    UpdatedSelectedItemInfo();
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "KFTTarget::VisibilityCallFunction Show");
    UIObjectBase::AptViewer_CallFunction("kftShow", 0, 0, 0, 0);
    UISimulatorSupport::play_sound(0x76D81C2A);
}

void KFTInteractorManager::ExitInteractionMode(bool placed)
{
    UISimulatorSupport::set_interactor_to_null();
    mTarget->ExitBBHMode(placed);
    mBBH->HideBuildBuyHUD();
    mTarget->ExitToolMode();
    _gd.mBuildBuyMode = 0;
}

void KFTTarget::SetupCraftingCamera()
{
    ESimsCam *camera = _gd.GetPlayerCamera();
    if (camera) {
        mCameraMode = camera->mMode;
        SimsCameraParameters *params = camera->mParams;
        mCameraZoom = camera->GetZoom();
        mCameraTilt = camera->GetTilt();
        mCameraMinZoom = params->mMinZoom;
        mCameraMaxZoom = params->mMaxZoom;
        mCameraMinTilt = params->mMinTilt;
        mCameraMaxTilt = params->mMaxTilt;
        params->mMaxTilt = 60.0f;
        params->mMinZoom = 8.0f;
        params->mMaxZoom = 20.0f;
        params->mMinTilt = 20.0f;
        if (camera->GetZoom() < 8.0f)
            camera->SetZoom(8.0f);
        else if (camera->GetZoom() > 20.0f)
            camera->SetZoom(20.0f);
        if (camera->GetTilt() < params->mMinTilt)
            camera->SetTilt(params->mMinTilt);
        else if (camera->GetTilt() > params->mMaxTilt)
            camera->SetTilt(params->mMaxTilt);
    }
}

void KFTTarget::RestoreCamera()
{
    ESimsCam *camera = _gd.GetPlayerCamera();
    if (camera) {
        SimsCameraParameters *params = camera->mParams;
        params->mMinZoom = mCameraMinZoom;
        params->mMaxZoom = mCameraMaxZoom;
        params->mMinTilt = mCameraMinTilt;
        params->mMaxTilt = mCameraMaxTilt;
        camera->SetMode((ESimsCam::CameraMode)mCameraMode);
        camera->SetZoom(mCameraZoom);
        camera->SetTilt(mCameraTilt);
        camera->CenterOnSelectedSim();
    }
}

int KFTInteractorManager::HutPlaceModeCallback(const InteractorModule::Interactor::CallbackData *data)
{
    switch (data->mState) {
    case 4:
        ExitInteractionMode(false);
        return 1;
    case 0:
        UIAUDIO::Instance()->PlaySound(0x3A8DE294);
        mTarget->mFireMarshall.UpdateFireCode();
        mExitTimer = 1.0f;
        return 1;
    case 7:
        if (_gd.mHud)
            _gd.mHud->ToggleHutObjectTransparency();
        return 1;
    case 8:
        ExitInteractionMode(false);
        return 1;
    }
    return 0;
}

void KFTInteractorManager::Initialize()
{
    if (!mBBH)
        mBBH = new BBHTarget(true);
}

// Refreshes the build/buy HUD and leaves the mode a second after the thing was placed.
void KFTInteractorManager::Update()
{
    if (mBBH && mBBH->IsBuildBuyHUDActive())
        mBBH->UpdateBuildBuyHUD();
    if (mExitTimer > 0.0f) {
        mExitTimer -= _dt;
        if (mExitTimer <= 0.0f)
            ExitInteractionMode(true);
    }
}

// One plan's row: what it takes and how much of it the tribe has, what it requires and whether
// the bench meets it, up to three motives, its name, description and icons. With the resource
// cheat, or in author mode, the tribe has everything.
int KFTTarget::AddRecord(const Plan *plan)
{
    BString2 text;
    KFTRecord *record = new KFTRecord;
    mRecords.push_back(record);
    InventoryItems *inventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
    ELocString string;
    char level_text[0x410];
    char value[32];
    int i;
    for (i = 0; i < plan->GetNumberOfResources(); i++) {
        const InventoryTokens *token = plan->GetResourceOutOfLine(i);
        int need = plan->GetResourceCount(i);
        if (need) {
            KFTResourceRecord *resource = new KFTResourceRecord;
            if (token->GetName(string))
                resource->mName.assign(string);
            resource->mShader = token->GetSmallShaderSymbol(false);
            if (resource->mShader == 0) {
                resource->mShader = token->GetLargeShaderSymbol(false);
                if (resource->mShader == 0)
                    resource->mShader = 0xD59C7BB5;
            }
            resource->mNeed = need;
            resource->mHave = 0;
            if (inventory)
                resource->mHave = inventory->GetTokenItemCount((s16)token->mID);
            if (PlanManager::cheatIgnoreResources || _gd.IsAuthorMode())
                resource->mHave = resource->mNeed;
            record->mResources[i] = resource;
        }
    }
    for (i = 0; i < plan->GetNumberOfRequirements(); i++) {
        int level = plan->GetRequirementLevel(i);
        KFTPlaceToolSkillRecord *requirement = new KFTPlaceToolSkillRecord;
        if (plan->GetRequirementName(i, string)) {
            requirement->mName.assign(string);
            if (level > 0) {
                requirement->mName.append((const u16 *)":\0 \0");
                Sprintf(level_text, "%d", level);
                text.assignDebug(level_text);
                requirement->mName.append(text, 0, 0xFFFFFFFF);
            }
        } else {
            requirement->mName.assign((const u16 *)"\0");
        }
        requirement->mShader = plan->GetRequirementShader(i);
        requirement->mMet = plan->DoesSimFillRequirement(i, mBench);
        record->mRequirements[i] = requirement;
    }
    for (i = 0; i < 3; i++) {
        if (i < plan->GetNumberOfMotivesForCatalog()) {
            record->mMotives[i] = plan->GetCatalogMotive(i);
            Sprintf(value, "%d", plan->GetCatalogValue(i));
            record->mMotiveValues[i].assignDebug(value);
        } else {
            record->mMotives[i] = -1;
        }
    }
    record->mPlanID = plan->mID;
    record->mPlanType = plan->mType;
    int guid = plan->mGUID;
    record->mGUID = guid;
    record->mNew = 0;
    if (plan->GetName(string))
        record->mName.assign(string);
    else
        record->mName.assign((const u16 *)"\0");
    if (plan->GetDescription(string))
        record->mDescription = string;
    else
        record->mDescription.assign((const u16 *)"\0");
    record->mSmallShader = plan->GetSmallShaderSymbol();
    record->mLargeShader = plan->GetLargeShaderSymbol();
    return 1;
}

void KFTInteractorManager::static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData *data)
{
    KFTInteractorManager *manager = (KFTInteractorManager *)data->mUserData;
    if (manager)
        manager->PlaceModeCallback(data);
}

void KFTInteractorManager::static_HutPlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData *data)
{
    KFTInteractorManager *manager = (KFTInteractorManager *)data->mUserData;
    if (manager)
        manager->HutPlaceModeCallback(data);
}

// Wii's UpdateBBHState, inlined on PS2.
inline void KFTInteractorManager::UpdateBBHStateInline(BBHPriceInfo *price, u32 shader, int mode,
                                                       bool sellingPig)
{
    mBBH->SetSellingPig(sellingPig);
    mBBH->SetBBHMode(mode);
    mBBH->SetCurrentPriceAndShaderID(price, shader);
}

// Starts the place tool on the plan's object: price 0 beside its icon. A plan whose object isn't
// in the folder gets a fallback GUID, but the missing selector is still asked for its own.
void KFTInteractorManager::EnterPlaceMode()
{
    if (mRecord && mRecord->mGUID) {
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(mRecord->mGUID);
        if (!selector)
            mRecord->mGUID = 0xB54AF253;
        BBHPriceInfo price;
        price.mPrice[1] = 1;
        price.mToolSet = true;
        UpdateBBHStateInline(&price, mRecord->mSmallShader, 0, false);
        InteractorModule::PlaceManipulator::PlaceManipulatorParams params;
        params.mPlayer = 0;
        params.mUserData = (int)this;
        params.mCallback = (void (*)(InteractorModule::Interactor::CallbackData &))static_PlaceManipulatorCallback;
        params.mGUID = selector->GetGUID();
        params.field_0x18 = 1;
        params.field_0x20 = 0;
        InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
    }
}

// The hut tool for a hut plan, whose blueprint and object are in HutDataTable. A plan not in the
// table gets the fallback pair.
void KFTInteractorManager::EnterHutPlacementMode(int plan)
{
    if (mRecord) {
        BBHPriceInfo price;
        price.mPrice[1] = 1;
        price.mToolSet = true;
        UpdateBBHStateInline(&price, mRecord->mSmallShader, 0, false);
        InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams params;
        params.mPlayer = 0;
        params.mUserData = (int)this;
        params.mCallback = (void (*)(InteractorModule::Interactor::CallbackData &))static_HutPlaceManipulatorCallback;
        params.mBlueprint = 0x57F67D7A;
        params.mGUID = 0xB54AF253;
        for (int i = 0; i < 39; i++) {
            if (KFTTarget::HutDataTable[i].mPlanID == plan) {
                params.mBlueprint = KFTTarget::HutDataTable[i].mBlueprint;
                params.mGUID = KFTTarget::HutDataTable[i].mGUID;
                if (_globals.mDisplayMotiveValues)
                    params.mGUID = 0xB54AF253;
                break;
            }
        }
        params.field_0x20 = 0;
        InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
    }
}

// Wii: cXObject::IsDoor, IsWindow and IsGate, inlined on PS2. cXObject.cpp has the members'
// own inline bodies.
static inline int GetPortalTree(cXObject *object)
{
    return object->mSelector->GetFnTable()->HasFunction(kObjEntryPortal);
}

static inline bool IsDoorInline(cXObject *object)
{
    bool door = false;
    if (object->GetTypeOutOfLine() == 8 && object->GetHeightOutOfLine() == 2 && (s16)GetPortalTree(object) != 0)
        door = true;
    return door;
}

static inline bool IsGateInline(cXObject *object)
{
    bool gate = false;
    if (object->GetTypeOutOfLine() == 8 && object->GetHeightOutOfLine() == 1 && (s16)GetPortalTree(object) != 0)
        gate = true;
    return gate;
}

static inline bool IsHutObject(cXObject *object) { return object->GetTypeOutOfLine() == 0x11; }

static inline bool IsWindowInline(cXObject *object)
{
    bool window = false;
    if (object->GetTypeOutOfLine() == 8 && (s16)GetPortalTree(object) == 0)
        window = true;
    return window;
}

// What the place tool reports: 0 placed, 4 and 8 leave, 7 shows or hides the huts. Placing
// tells PlanManager the plan is made and starts the second after which the mode ends. In author
// mode a placed part of a building also runs its tree 0x1FC.
int KFTInteractorManager::PlaceModeCallback(const InteractorModule::Interactor::CallbackData *data)
{
    InteractorModule::PlaceManipulator::CallbackData *place =
        (InteractorModule::PlaceManipulator::CallbackData *)data;
    switch (place->mState) {
    case 4:
        ExitInteractionMode(false);
        return 1;
    case 0:
        if (_gd.IsAuthorMode() && place->field_0x14) {
            cXObject *object = ((cXObject *)place->field_0x14)->GetInteractionLeader();
            if (object) {
                if (IsHutObject(object) || IsDoorInline(object) || IsWindowInline(object)
                    || object->IsStructure() || object->IsRoof() || IsGateInline(object))
                    object->RunCheckTree(object->mSelector->mBehavior, object->GetID(), 0x1FC, 0);
            }
        }
        PlanManager::GetInstance()->ObjectPlanPlaced(mRecord->mGUID);
        UIAUDIO::Instance()->PlaySound(0x3A8DE294);
        mTarget->mFireMarshall.UpdateFireCode();
        mExitTimer = 1.0f;
        return 1;
    case 7:
        if (_gd.mHud)
            _gd.mHud->ToggleHutObjectTransparency();
        return 1;
    case 8:
        ExitInteractionMode(false);
        return 1;
    }
    return 0;
}

// The highlighted plan's picture, and the icons of what it takes, what it needs and what it
// fills. Anything it lacks gets the blank picture.
void KFTTarget::UpdatedSelectedItemInfo()
{
    KFTRecord *record = GetCurrentItem();
    if (record) {
        if (record->mLargeShader)
            Install2DObject("KFT_ObjDisp2D", record->mLargeShader, 0);
        else if (record->mSmallShader)
            Install2DObject("KFT_ObjDisp2D", record->mSmallShader, 0);
        else
            Install2DObject("KFT_ObjDisp2D", get_blank_shader_id(), 0);
        int i;
        for (i = 0; i < 5; i++) {
            u32 shader = get_blank_shader_id();
            if (record->mResources[i])
                shader = record->mResources[i]->mShader;
            Install2DObject(mResourceIconNames.GetString(i), shader, 0);
        }
        for (i = 0; i < 3; i++) {
            u32 shader = get_blank_shader_id();
            if (record->mRequirements[i])
                shader = record->mRequirements[i]->mShader;
            Install2DObject(mPTSIconNames.GetString(i), shader, 0);
        }
        for (i = 0; i < 3; i++) {
            u32 shader = get_blank_shader_id();
            if (record->mMotives[i] >= 0)
                shader = UISimulatorSupport::MotiveShaderIDs[record->mMotives[i] % 18];
            Install2DObject(mMotiveIconNames.GetString(i), shader, 0);
        }
    } else {
        BlankAllGridItemShaders();
        Install2DObject("KFT_ObjDisp2D", 0x9F93FF74, 0);
    }
}

// The screen's lists fill from the plans the mode covers; it opens on the plan highlighted last
// when the mode is the same as last time.
KFTTarget::KFTTarget(int mode, UIObjectBase *notify)
    : mItemNames("KFT_item%s", 20, 2), mResourceIconNames("KFT_ResourceIcon%s", 6, 1),
      mPTSIconNames("KFT_PTSIcon%s", 3, 1), mMotiveIconNames("KFT_MotiveIcon%s", 3, 1),
      mMotiveValueNames("KFT_MotiveValue%s", 3, 1), mResourceValueNames("KFT_ResourceValue%s", 5, 1),
      mResourceColorNames("KFT_ResourceColor%s", 5, 1), mResourceNameNames("KFT_ResourceName%s", 5, 1),
      mPTSColorNames("KFT_PTSColor%s", 3, 1), mPTSNameNames("KFT_PTSName%s", 3, 1), mFilter(0), mIndex(0),
      mRecords(static_cast<const eastl::allocator &>(eastl::allocator())), field_0x19c(0), mInToolMode(0), mNotifyTarget(notify)
{
    mRecords.reserve(0x20);
    mMode = mode;
    mBench = PLNTarget::m_object;
    m_planCrafted = 0;
    if (m_lastMode == mode)
        mIndex = m_lastIndex;
    m_lastMode = mode;
    UI_OBJECT_FUNCTORS(KFTTarget);
    mBankName = "KFTTarget";
    UIObjectBaseInit();
    int i;
    for (i = 0; i < 5; i++) {
        InstallGetVariableCommand(mResourceColorNames.GetString(i));
        InstallGetLocalizableCommand(mResourceNameNames.GetString(i));
        InstallGetLocalizableCommand(mResourceValueNames.GetString(i));
    }
    for (i = 0; i < 3; i++) {
        InstallGetVariableCommand(mPTSColorNames.GetString(i));
        InstallGetLocalizableCommand(mPTSNameNames.GetString(i));
    }
    for (i = 0; i < 3; i++)
        InstallGetLocalizableCommand(mMotiveValueNames.GetString(i));
    BlankAllGridItemShaders();
    InstallGetVariableCommand("KFT_exists");
    InstallGetVariableCommand("KFT_SelectedCell");
    InstallGetVariableCommand("KFT_ResourceBoxCount");
    InstallGetVariableCommand("KFT_MotiveBoxCount");
    InstallGetVariableCommand("KFT_EnableBuildCallout");
    InstallGetVariableCommand("KFT_TotInv");
    InstallGetVariableCommand("KFT_NewInv");
    InstallGetVariableCommand("KFT_UnavInv");
    InstallGetVariableCommand("KFT_Circle");
    InstallGetVariableCommand("KFT_Display3D");
    InstallSetVariableCommand("KFT_Accept");
    InstallSetVariableCommand("KFT_Cancel");
    InstallSetVariableCommand("KFT_Pause");
    InstallSetVariableCommand("KFT_ShowCallback");
    InstallSetVariableCommand("KFT_HideCallback");
    InstallSetVariableCommand("KFT_Hi");
    InstallSetVariableCommand("KFT_ScrollCB");
    InstallSetVariableCommand("KFT_ShadMax");
    InstallSetVariableCommand("KFT_ShadToItem");
    InstallGetLocalizableCommand("KFT_ScreenTitle");
    InstallGetLocalizableCommand("KFT_PlanName");
    InstallGetLocalizableCommand("KFT_PlanDescription");
    Install2DObject("KFT_ObjDisp2D", get_blank_shader_id(), 0);
    bool found = false;
    for (int icon = 0; icon < 34 && !found; icon++) {
        if (mMode == TitleIconTable[icon].mMode || TitleIconTable[icon].mMode == 0) {
            Install2DObject("KFT_TitleIcon", TitleIconTable[icon].mShader, 0);
            found = true;
        }
    }
    InstallAudio("KFT_SND_BROWSE", 0x64AC15);
    InstallAudio("KFT_SND_ERR", 0x6E2778B7);
    InstallAudio("KFT_SND_SEL", 0x374BDCEA);
    InstallAudio("KFT_SND_CANCEL", 0x2AAFF358);
    InstallAudio("KFT_SND_OPEN", 0xCD34ABDC);
    InstallAudio("KFT_SND_SEL_PLAN", 0xD0776A23);
    mFilter = pushAptButtonFilterALL("KFTTarget");
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4b);
    PopulateRecordsForMode(mode);
    for (int item = 0; item < 20; item++) {
        bool blank = true;
        if (item < (int)mRecords.size()) {
            KFTRecord *record = mRecords[item];
            if (record && record->mSmallShader) {
                Install2DObject(mItemNames.GetString(item), record->mSmallShader, 0);
                blank = false;
            }
        }
        if (blank)
            Install2DObject(mItemNames.GetString(item), get_blank_shader_id(), 0);
    }
    UpdatedSelectedItemInfo();
    SetupCraftingCamera();
    UIAUDIO::Instance()->PlaySound(0xFEF93D04);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x48);
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "KFTTarget::KFTTarget");
    H2DTarget::IncPause(false);
}
