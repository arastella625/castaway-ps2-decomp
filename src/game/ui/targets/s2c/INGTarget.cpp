#include "game/ui/targets/s2c/INGTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/utility/BString2.h"
#include "game/statemachine/StateMachineFlow.h"
#include "game/AptViewer.h"
#include "game/UIDB.h"
#include "game/ui/core/UIQDTarget.h"

INGTarget::INGTarget()
    : field_0x8c("CAT_item%s", 25, 2), field_0x94("FCI_option_icon_%s", 4, 2),
      field_0x9c("CAT_TabIcon%s", 9, 1), field_0xa4("CAT_MotiveIcon%s", 4, 1), mMode(1), mObjectID(0),
      mFilter(0), mHelpPage(0), mCurrentTab(0), mCurrentItem(0), mCurrentMix(0), mGoRecipe(0),
      field_0x1cd4(0), mLoadScreens(true)
{
    UI_OBJECT_FUNCTORS(INGTarget);
    mBankName = "INGTarget";
    UIObjectBaseInit();
    mDialogTimer = 600.0f;
    mDialogEnded = false;
    mMode = UIDB::UIDBGetInt("ING_Mode");
    switch (mMode) {
    case 1:
        m_sNumberOfItemsToTransfer = 1;
        break;
    case 2:
        m_sNumberOfItemsToTransfer = 3;
        break;
    case 0:
    default:
        mMode = 1;
        m_sNumberOfItemsToTransfer = 1;
        break;
    }
    mObjectID = UIDB::UIDBGetInt("ING_FoodID");
    InstallGetVariableCommand("CAT_exists");
    InstallGetVariableCommand("CAT_InitVisible");
    InstallGetVariableCommand("CAT_GetTabCount");
    InstallGetVariableCommand("CAT_ShowObjDisp2D");
    InstallGetVariableCommand("CAT_ShowObjDisp3D");
    InstallGetVariableCommand("CAT_SelectedTab");
    InstallGetVariableCommand("CAT_GetInitialTab");
    InstallGetVariableCommand("CAT_SelectedCell");
    InstallGetVariableCommand("CAT_MotiveBoxCount");
    InstallGetVariableCommand("CAT_UseFirstInfoLine");
    InstallGetVariableCommand("CAT_UseSecondInfoLine");
    InstallGetVariableCommand("CAT_HiliteMoney");
    InstallGetVariableCommand("CAT_HilitePoints");
    InstallGetVariableCommand("CAT_UseMotiveText0");
    InstallGetVariableCommand("CAT_UseMotiveText1");
    InstallGetVariableCommand("CAT_UseMotiveText2");
    InstallGetVariableCommand("CAT_UseMotiveText3");
    InstallGetVariableCommand("CAT_UseGridBuyAni");
    InstallGetVariableCommand("CAT_ItemCount");
    InstallGetVariableCommand("CAT_ShowGrab");
    InstallGetVariableCommand("CAT_Count");
    InstallGetVariableCommand("CAT_TotInv");
    InstallGetVariableCommand("CAT_NewInv");
    InstallGetVariableCommand("CAT_UnavInv");
    InstallGetVariableCommand("FCI_exists");
    InstallGetVariableCommand("MMU_exists");
    InstallGetVariableCommand("FCI_hilite");
    InstallGetVariableCommand("FCI_showDone");
    InstallGetVariableCommand("FCI_count");
    InstallSetVariableCommand("CAT_TabsReady");
    InstallSetVariableCommand("CAT_CurrTab");
    InstallSetVariableCommand("CAT_Accept");
    InstallSetVariableCommand("CAT_Cancel");
    InstallSetVariableCommand("CAT_ShowCallback");
    InstallSetVariableCommand("CAT_HideCallback");
    InstallSetVariableCommand("CAT_ShowHelp");
    InstallSetVariableCommand("CAT_Pause");
    InstallSetVariableCommand("CAT_Hi");
    InstallSetVariableCommand("CAT_ScrollCB");
    InstallSetVariableCommand("CAT_ShadMax");
    InstallSetVariableCommand("CAT_ShadToItem");
    InstallSetVariableCommand("FCI_Choice");
    InstallSetVariableCommand("FCI_Remove");
    InstallSetVariableCommand("FCI_GoRecipe");
    InstallSetVariableCommand("FCI_HideCallback");
    InstallSetVariableCommand("FCI_RefreshCallback");
    InstallSetVariableCommand("FCI_ShowCallback");
    InstallGetLocalizableCommand("CAT_TabName");
    InstallGetLocalizableCommand("CAT_ScreenTitle");
    InstallGetLocalizableCommand("CAT_ObjName");
    InstallGetLocalizableCommand("CAT_ObjPrice");
    InstallGetLocalizableCommand("CAT_ObjDescription");
    InstallGetLocalizableCommand("CAT_ObjInfo1");
    InstallGetLocalizableCommand("CAT_ObjInfo2");
    InstallGetLocalizableCommand("CAT_MotiveValue0");
    InstallGetLocalizableCommand("CAT_MotiveValue1");
    InstallGetLocalizableCommand("CAT_MotiveValue2");
    InstallGetLocalizableCommand("CAT_MotiveValue3");
    InstallGetLocalizableCommand("CAT_Money");
    InstallGetLocalizableCommand("CAT_Points");
    InstallGetLocalizableCommand("CAT_XCallout");
    InstallGetLocalizableCommand("FCI_option_00");
    InstallGetLocalizableCommand("FCI_option_01");
    InstallGetLocalizableCommand("FCI_option_02");
    InstallGetLocalizableCommand("FCI_option_03");
    InstallGetLocalizableCommand("FCI_price_00");
    InstallGetLocalizableCommand("FCI_price_01");
    InstallGetLocalizableCommand("FCI_price_02");
    InstallGetLocalizableCommand("FCI_price_03");
    InstallGetLocalizableCommand("FCI_pricetotal");
    InstallAudio("CAT_SND_TAB_CHNG", 0x93914889);
    InstallAudio("CAT_SND_BROWSE", 0x64AC15);
    InstallAudio("CAT_SND_SEL", 0x374BDCEA);
    InstallAudio("CAT_SND_CANCEL", 0x2AAFF358);
    InstallAudio("FCI_SndOpen", 0x649E20F6);
    InstallAudio("FCI_SndClose", 0xA9FA57FC);
    InstallAudio("FCI_SndNavigate", 0x64AC15);
    InstallAudio("FCI_SndCancel", 0xA9FA57FC);
    mFilter = pushAptButtonFilterALL("INGTarget");
    mFridge.Initialize(s_RefrigeratorLevel);
    CURTarget::Instance()->DelVisibilityRef(mCursorRef, "INGTarget::INGTarget");
    for (u32 i = 0; i < 4; i++)
        Install2DObject(field_0x94.GetString(i), 0x9F93FF74, 0);
    Install2DObject("CAT_ObjDisp2D", get_blank_shader_id(), 0);
    Install2DObject("FCI_icon", 0x7F9C05F1, 0);
    Install2DObject("CAT_TitleIcon", 0x7F9C05F1, 0);
    Install2DObject(field_0xa4.GetString(0), UISimulatorSupport::MotiveShaderIDs[4], 0);
    Install2DObject(field_0xa4.GetString(1), UISimulatorSupport::MotiveShaderIDs[0], 0);
    Install2DObject(field_0xa4.GetString(2), UISimulatorSupport::MotiveShaderIDs[3], 0);
    Install2DObject(field_0xa4.GetString(3), 0x9F93FF74, 0);
    InstallCurrentTabShaders();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
}

RefrigeratorIngredient::RefrigeratorIngredient()
    : mToken(0), mFromInventory(false), mAvailable(0), mCount(0)
{
}

// The Wii's version also moves the pointer cursor; PS2 has no pointer.
// Wii skips the cursor call when a _globals byte (+0x3B7) is set, calls DelVisibilityRef and
// turns off the Apt viewer's analog navigation; PS2 does neither.
INGTarget::~INGTarget()
{
    UIObjectBaseClean();
    if (!mLoadScreens) {
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4d);
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x47);
    }
    CURTarget::Instance()->AddVisibilityRef(mCursorRef, "INGTarget::~INGTarget");
    UIObjectBase::popAptButtonFilter(mFilter);
    SetRefrigeratorLevel(0);
}

void INGTarget::Update()
{
    if (mLoadScreens && !_globals.mScreenManager->IsScreenManaged((UIScreenID)0x47)) {
        _globals.mScreenManager->LoadUIScreen((UIScreenID)0x47);
        _globals.mScreenManager->LoadUIScreen((UIScreenID)0x4d);
        mLoadScreens = false;
    }
    if (!mDialogEnded && mDialogTimer > 0.0f) {
        mDialogTimer -= _dt;
        if (mDialogTimer <= 0.0f) {
            mDialogEnded = true;
            EndDialog(false);
        }
    }
}

// Two help pages: after the first, ask Flash to show the help again; after the second, wrap.
void INGTarget::onHelpDialogSelection(int selection)
{
    if (++mHelpPage < 2)
        SetVariable("CAT_ShowHelp", "");
    else
        mHelpPage = 0;
}

void INGTarget::exit_ingredients_dialog_selection_callback(int selection)
{
    if (selection == 0)
        EndDialog(false);
}

void INGTarget::ShowHelpDialog()
{
    if (mHelpPage >= 2)
        mHelpPage = 0;
    const char *button = 0;
    if (mHelpPage != 1)
        button = "ok";
    mHelpDialog.SpawnHelpDialog("fc_help_title", ING_HelpBodyIDs[mHelpPage], this, false, button);
}

void INGTarget::SetFlashVisibilityState(bool visible)
{
    if (visible) {
        UISimulatorSupport::play_sound(0x649e20f6);
        AptViewer_CallFunction("catShow", 0, 0, 0, 0);
        AptViewer_CallFunction("fciHide", 0, 0, 0, 0);
        _globals.mScreenManager->SetHandlesInput((UIScreenID)0x4d, false);
    } else {
        UISimulatorSupport::play_sound(0xa9fa57fc);
        AptViewer_CallFunction("catHide", 0, 0, 0, 0);
        AptViewer_CallFunction("fciRefresh", 0, 0, 0, 0);
        _globals.mScreenManager->SetHandlesInput((UIScreenID)0x4d, true);
    }
}

// The big picture of the ingredient under the cursor.
void INGTarget::UpdateCurrentItemInfo()
{
    RefrigeratorIngredient *item = GetCurrentIngredientInline();
    Install2DObject("CAT_ObjDisp2D", item ? item->GetLargeShader() : get_blank_shader_id(), 0);
}

void INGTarget::UpdatePlateShaders()
{
    for (int i = 0; i < 4; i++) {
        RefrigeratorIngredient *item = mPlate.GetItem(i);
        Install2DObject(field_0x94.GetString(i),
                        item ? item->GetShader() : get_blank_shader_id(), 0);
    }
}

RefrigeratorIngredient *INGTarget::GetCurrentIngredient()
{
    return mFridge.GetItem(mCurrentTab, mCurrentItem);
}

RefrigeratorIngredient *INGTarget::GetCurrentMixIngredient()
{
    return mPlate.GetItem(mCurrentMix);
}

int RefrigeratorManager::GetTabFromIng(const IngredientToken *token)
{
    // The row's pointer to its IngredientType row, whose first column is the type's ID.
    const s16 *type;
    if (token == 0 || (type = (const s16 *)token->pad_0x4) == 0)
        return -1;
    return GetTabIndexFromIngID(type[0]);
}

int RefrigeratorManager::GetTabIndexFromIngID(int id)
{
    u32 tab = id - 1;
    if (tab > 8)
        return -1;
    return tab;
}

#ifdef NON_MATCHING
// 90 of 99 words (aligned): the game loads the second to fourth plate slots straight into
// $a2, $a3 and $t0 with a branch-likely; this build loads each through $v0. The first one
// matches. Tried: GetIngredient as if/return either way round, ?:, a local token, an item
// local, through GetItem; the four tokens as locals in either order; the id in a local.
// Accepting makes the meal from what is on the plate and uses the ingredients up; the tree
// that opened the screen gets 1 when the meal was made. Then the flow goes back to state 10.
int INGTarget::EndDialog(bool accepted)
{
    if (!mPlate.ReadyForMeal())
        accepted = false;
    if (accepted)
        accepted = PlateManager::configure_object(mObjectID, mPlate.GetIngredient(0), mPlate.GetIngredient(1),
                                                  mPlate.GetIngredient(2), mPlate.GetIngredient(3));
    if (accepted)
        mPlate.ConsumeIngredients();
    long code = 0;
    if (accepted)
        code = 1;
    cXObject::overrideDialogReturnCode = code;
    StateMachineFlow::SetFlowRequest((StateMachineFlow::eGameState)10);
    UISimulatorSupport::play_sound(0xA9FA57FC);
    return 1;
}
#endif

int INGTarget::SetRefrigeratorLevelOutOfLine(int level)
{
    int old = s_RefrigeratorLevel;
    s_RefrigeratorLevel = level;
    return old;
}

int INGTarget::GetMealMultiplier()
{
    return m_sNumberOfItemsToTransfer;
}

// Whether a helping can go on the plate: not twice, and not more than the inventory has.
bool RefrigeratorIngredient::AvailableForMeal(int cost, bool onPlate)
{
    if (mToken == 0)
        return false;
    if (mCount > 0 && !onPlate)
        return false;
    if (mFromInventory)
        return mAvailable >= INGTarget::GetMealMultiplier();
    return true;
}

// The columns are words here, as in MSOItemManager::TokenItemAllowable.
int RefrigeratorIngredient::GetMotValueInt(int kind)
{
    switch (kind) {
    case 1:
    default:
        return ((const int *)mToken)[0x10 / 4];
    case 2:
        return ((const int *)mToken)[0xc / 4];
    case 3:
        return ((const int *)mToken)[0x18 / 4];
    }
}

bool PlateManager::AddIngredient(RefrigeratorIngredient *item, int i)
{
    if (i < 0 || i >= 4 || item == 0 || !item->AvailableForMealInline(mCost, false))
        return false;
    if (mItems[i] && mItems[i]->AvailableOnPlate())
        mItems[i]->MoveToFridge(mCost);
    mItems[i] = item;
    item->MoveToPlate(mCost);
    return true;
}

// Wii: cXObject::GetAttr and SetAttr.
static inline s16 get_attr(cXObject *object, int index)
{
    return object->mAttrs[index];
}

static inline void set_attr(cXObject *object, int index, s16 value)
{
    object->mAttrs[index] = value;
}

// Wii's name, which starts in lower case there too. Nothing for a zero.
static inline void add_attr(cXObject *object, int index, int value)
{
    if (value)
        set_attr(object, index, get_attr(object, index) + value);
}

// Finds the dish the four make and writes it into the meal object's attributes: the dish's ID in
// 14, the sums of the ingredients' columns in 0 to 12 and the dish's own columns in 15 to 27.
bool PlateManager::configure_object(s16 id, const IngredientToken *a, const IngredientToken *b,
                                    const IngredientToken *c, const IngredientToken *d)
{
    IngredientManager *manager = GetIngredientManager();
    if (!manager || !GetObjectModule())
        return false;
    cXObject *object = GetObjectModule()->GetObjectFromID(id);
    if (!object)
        return false;
    const IngredientToken *tokens[4] = { a, b, c, d };
    s16 types[4];
    memset(types, 0, sizeof(types));
    for (u32 i = 0; i < 4; i++) {
        if (tokens[i] && tokens[i]->pad_0x4)
            types[i] = *(const s16 *)tokens[i]->pad_0x4; // its IngredientType row's ID
    }
    const s16 *result = (const s16 *)manager->FindFoodResult(types[0], types[1], types[2], types[3]);
    if (!result)
        return false;
    set_attr(object, 14, result[0]);
    set_attr(object, 0, 0);
    set_attr(object, 1, 0);
    set_attr(object, 2, 0);
    set_attr(object, 3, 0);
    set_attr(object, 7, 0);
    set_attr(object, 8, 0);
    set_attr(object, 9, 0);
    set_attr(object, 10, 0);
    set_attr(object, 12, 0);
    for (int i = 0; i < 4; i++) {
        if (tokens[i]) {
            add_attr(object, 0, ((const int *)tokens[i])[0xc / 4]);
            add_attr(object, 1, ((const int *)tokens[i])[0x10 / 4]);
            add_attr(object, 2, ((const int *)tokens[i])[0x14 / 4]);
            add_attr(object, 3, ((const int *)tokens[i])[0x18 / 4]);
            add_attr(object, 7, ((const int *)tokens[i])[0x2c / 4]);
            add_attr(object, 8, ((const int *)tokens[i])[0x30 / 4]);
            add_attr(object, 9, ((const int *)tokens[i])[0x20 / 4]);
            add_attr(object, 10, ((const int *)tokens[i])[0x28 / 4]);
            add_attr(object, 12, ((const int *)tokens[i])[0x24 / 4]);
        }
    }
    set_attr(object, 15, result[10]);
    set_attr(object, 17, result[11]);
    set_attr(object, 19, result[12]);
    set_attr(object, 21, result[13]);
    set_attr(object, 23, result[14]);
    set_attr(object, 25, result[15]);
    set_attr(object, 27, result[16]);
    return true;
}

void INGTarget::InstallCurrentTabShaders()
{
    for (u32 i = 0; i < 9; i++) {
        RefrigeratorTab *tab = mFridge.GetTab(i);
        Install2DObject(field_0x9c.GetString(i),
                        tab ? tab->GetShader(i == mCurrentTab) : get_blank_shader_id(), 0);
    }
}

static const char sEmpty[] = "";

// How many the inventory has of each item in the tab, with commas; -1 for a bought one.
char *INGTarget::GetCountList()
{
    int count = mFridge.GetTab(mCurrentTab)->GetCount();
    if (count == 0)
        return 0;
    char *list = (char *)SimsAptMalloc(count * 5 + 1);
    strcpy(list, sEmpty);
    char *end = list;
    for (int i = 0; i < count; i++) {
        int available = mFridge.GetItem(mCurrentTab, i)->GetCount();
        Sprintf(end, "%d,", available);
        end += strlen(end);
    }
    return list;
}

// The numbers of the tab's items that a helping can't be taken from, with commas.
char *INGTarget::GetUnavailableList()
{
    int count = mFridge.GetTab(mCurrentTab)->GetCount();
    if (count == 0)
        return 0;
    char *list = (char *)SimsAptMalloc(count * 5 + 1);
    strcpy(list, sEmpty);
    char *end = list;
    for (int i = 0; i < count; i++) {
        if (!mFridge.GetItem(mCurrentTab, i)->AvailableForMealInline(mPlate.GetMealCost(), true)) {
            Sprintf(end, i < 10 ? "0%d," : "%d,", i);
            end += strlen(end);
        }
    }
    return list;
}

// CAT_ShadToItem is "slot,item". FCI_ is the plate: a choice opens the fridge for a slot.
void INGTarget::SetVariable(const char *name, const char *value)
{
    char text[64];
    mDialogTimer = 600.0f;
    text[0] = 0;
    if (varcmp("CAT_TabsReady", name)) {
    } else if (varcmp("CAT_CurrTab", name)) {
        Sscanf(value, "%d", &mCurrentTab);
        if ((u32)mCurrentTab >= 9)
            mCurrentTab = 0;
        InstallCurrentTabShaders();
    } else if (varcmp("CAT_Accept", name)) {
        RefrigeratorIngredient *item = GetCurrentIngredient();
        if (item && item->AvailableForMealInline(mPlate.GetMealCost(), false)) {
            UISimulatorSupport::play_sound(0x2d3ace21);
            mPlate.AddIngredient(item, mCurrentMix);
            UpdatePlateShaders();
            SetFlashVisibilityState(false);
        }
    } else if (varcmp("CAT_Cancel", name)) {
        SetFlashVisibilityState(false);
    } else if (varcmp("CAT_ShowCallback", name)) {
    } else if (varcmp("CAT_HideCallback", name)) {
    } else if (varcmp("CAT_ShowHelp", name)) {
        ShowHelpDialog();
    } else if (varcmp("CAT_Pause", name)) {
    } else if (varcmp("CAT_Hi", name)) {
        Sscanf(value, "%d", &mCurrentItem);
        UpdateCurrentItemInfo();
    } else if (varcmp("CAT_ScrollCB", name)) {
    } else if (varcmp("CAT_ShadMax", name)) {
        int max = 0;
        Sscanf(value, "%d", &max);
    } else if (varcmp("CAT_ShadToItem", name)) {
        int slot;
        int item;
        Sscanf(value, "%d,%d", &slot, &item);
        if ((u32)slot < 25) {
            u32 shader = get_blank_shader_id();
            if (item >= 0) {
                RefrigeratorIngredient *ingredient = mFridge.GetItem(mCurrentTab, item);
                if (ingredient)
                    shader = ingredient->GetShader();
            }
            Install2DObject(field_0x8c.GetString(slot), shader, 0);
        }
    } else if (varcmp("FCI_Choice", name)) {
        if (varcmp("done", value)) {
            EndDialog(true);
        } else if (varcmp("cancel", value)) {
            EndDialog(false);
        } else {
            Sscanf(value, "%d", &mCurrentMix);
            SetFlashVisibilityState(true);
        }
    } else if (varcmp("FCI_Remove", name)) {
        Sscanf(value, "%d", &mCurrentMix);
        mPlate.RemoveIngredient(GetCurrentMixIngredient(), mCurrentMix);
        UpdatePlateShaders();
    } else if (varcmp("FCI_GoRecipe", name)) {
        if (mGoRecipe == 0)
            mGoRecipe = 1;
    } else if (varcmp("FCI_HideCallback", name)) {
    } else if (varcmp("FCI_RefreshCallback", name)) {
    } else if (varcmp("FCI_ShowCallback", name)) {
    }
}

// The values GetVariable copies; as arrays, not literals, strcpy stays a call.
static const char sLoaded[] = "loaded";
static const char sZero[] = "0";
static const char sOne[] = "1";
static const char sThree[] = "3";
static const char sMinusOne[] = "-1";

int INGTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x80);
    memset(result, 0, 0x80);
    // The original asks for CAT_exists twice.
    if (varcmp(name, "CAT_exists") || varcmp(name, "CAT_exists")) {
        strcpy(result, sLoaded);
    } else if (varcmp(name, "CAT_InitVisible")) {
        strcpy(result, sZero);
    } else if (varcmp(name, "CAT_GetTabCount")) {
        Sprintf(result, "%d", 9);
    } else if (varcmp(name, "CAT_ShowObjDisp2D")) {
        strcpy(result, sOne);
    } else if (varcmp(name, "CAT_ShowObjDisp3D")) {
        strcpy(result, sZero);
    } else if (varcmp(name, "CAT_SelectedTab")) {
        Sprintf(result, "%d", mCurrentTab);
    } else if (varcmp(name, "CAT_GetInitialTab")) {
        strcpy(result, sZero);
    } else if (varcmp(name, "CAT_SelectedCell")) {
        strcpy(result, sZero);
    } else if (varcmp(name, "CAT_MotiveBoxCount")) {
        if (GetCurrentIngredient())
            strcpy(result, sThree);
        else
            strcpy(result, sZero);
    } else if (varcmp(name, "CAT_UseFirstInfoLine")) {
        strcpy(result, sOne);
    } else if (varcmp(name, "CAT_UseSecondInfoLine")) {
        strcpy(result, sZero);
    } else if (varcmp(name, "CAT_HiliteMoney")) {
        strcpy(result, sOne);
    } else if (varcmp(name, "CAT_HilitePoints")) {
        strcpy(result, sZero);
    } else if (strncmp("CAT_UseMotiveText", name, 0x11) == 0) {
        strcpy(result, sOne);
    } else if (varcmp(name, "CAT_UseGridBuyAni")) {
        strcpy(result, sZero);
    } else if (varcmp(name, "CAT_ShowGrab")) {
        strcpy(result, sZero);
    } else if (varcmp(name, "CAT_ItemCount")) {
        strcpy(result, sMinusOne);
    } else if (varcmp(name, "CAT_TotInv")) {
        int count = mFridge.GetTab(mCurrentTab)->GetCount();
        Sprintf(result, "%d", count);
    } else if (varcmp(name, "CAT_NewInv")) {
        strcpy(result, sEmpty);
    } else if (varcmp(name, "CAT_Count")) {
        char *list = GetCountList();
        if (list) {
            SimsAptFreeFunc(result);
            result = list;
            strlen(result);
        }
    } else if (varcmp(name, "CAT_UnavInv")) {
        char *list = GetUnavailableList();
        if (list && strlen(list)) {
            SimsAptFreeFunc(result);
            result = list;
            strlen(result);
        }
    } else if (varcmp(name, "FCI_exists") || varcmp(name, "MMU_exists")) {
        strcpy(result, sLoaded);
    } else if (varcmp(name, "FCI_hilite")) {
        Sprintf(result, "0%d", mCurrentMix);
    } else if (varcmp(name, "FCI_showDone")) {
        Sprintf(result, "%d", mPlate.ReadyForMeal());
    } else if (varcmp(name, "FCI_count")) {
        if (s_RefrigeratorLevel > 4)
            s_RefrigeratorLevel = 4;
        if (s_RefrigeratorLevel < 1)
            s_RefrigeratorLevel = 1;
        Sprintf(result, "%d", s_RefrigeratorLevel);
    }
    strlen(result);
    return (int)result;
}

static const u16 sMissingName[] = {
    '<', 'C', 'O', 'L', 'O', 'R', '_', 'F', 'F', 'F', 'F', '0', '0', '0', '0', '>', '-', 'm', 'i',
    's', 's', 'i', 'n', 'g', '_', 'n', 'a', 'm', 'e', '-', '_', 'i', 'n', 'g', 'r', 'e', 'd', 'i',
    'e', 'n', 't', '_', 'I', 'D', '=', 0
};
static const u16 sMissingDescription[] = {
    '<', 'C', 'O', 'L', 'O', 'R', '_', 'F', 'F', 'F', 'F', '0', '0', '0', '0', '>', '-', 'm', 'i',
    's', 's', 'i', 'n', 'g', '_', 'd', 'e', 's', 'c', 'r', 'i', 'p', 't', 'i', 'o', 'n', '-', '_',
    'i', 'n', 'g', 'r', 'e', 'd', 'i', 'e', 'n', 't', '_', 'I', 'D', '=', 0
};

// A name may come with a 0 or a 1 in front.
int INGTarget::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    memset(text, 0, sizeof(text));
    if (name[0] == '0' || name[0] == '1')
        name++;
    if (varcmp("CAT_TabName", name)) {
        RefrigeratorTab *tab = mFridge.GetTab(mCurrentTab);
        if (!tab)
            return 0;
        tab->GetName(text);
    } else if (varcmp("CAT_ScreenTitle", name)) {
        ewcscpy(text, _globals.GetPDAString("fc_title"));
    } else if (varcmp("CAT_ObjName", name)) {
        RefrigeratorIngredient *item = GetCurrentIngredient();
        if (!item)
            return 0;
        item->GetName(text);
        if (ewcslen(text) < 2) {
            char number[32];
            Sprintf(number, "%d", item->mToken->mID);
            BString2 id;
            id.assignDebug(number);
            ewcscpy(text, sMissingName);
            ewcscat(text, id.c_str());
        }
    } else if (varcmp("CAT_ObjPrice", name)) {
        RefrigeratorIngredient *item = GetCurrentIngredient();
        if (!item)
            return 0;
        item->GetCostString(text, mPlate.GetMealCost(), false);
    } else if (varcmp("CAT_ObjInfo1", name)) {
    } else if (varcmp("CAT_ObjInfo2", name)) {
    } else if (varcmp("CAT_ObjDescription", name)) {
        RefrigeratorIngredient *item = GetCurrentIngredient();
        if (!item)
            return 0;
        item->GetDescription(text);
        if (ewcslen(text) < 2) {
            char number[32];
            Sprintf(number, "%d", item->mToken->mID);
            BString2 id;
            id.assignDebug(number);
            ewcscpy(text, sMissingDescription);
            ewcscat(text, id.c_str());
        }
    } else if (strncmp("CAT_MotiveValue", name, 0xf) == 0) {
        int i = 0;
        if (Sscanf(name, "CAT_MotiveValue%d", &i) != 1)
            return 0;
        RefrigeratorIngredient *item = GetCurrentIngredient();
        if (!item)
            return 0;
        item->GetMotValue(text, i + 1);
    } else if (varcmp("CAT_Money", name)) {
    } else if (varcmp("CAT_Points", name)) {
    } else if (varcmp("CAT_XCallout", name)) {
    } else if (strncmp("FCI_option_", name, 0xb) == 0) {
        int i = 0;
        if (Sscanf(name, "FCI_option_%d", &i) != 1)
            return 0;
        RefrigeratorIngredient *item = mPlate.GetItem(i);
        if (!item) {
            ewcscpy(text, _globals.GetPDAString("fc_add_ing"));
        } else {
            item->GetName(text);
            if (m_sNumberOfItemsToTransfer != 1) {
                char number[1024];
                Sprintf(number, "(%d) ", m_sNumberOfItemsToTransfer);
                BString2 label;
                label.assignDebug(number);
                label.append(text);
                ewcscpy(text, label.c_str());
            }
        }
    } else if (strncmp("FCI_price_", name, 0xa) == 0) {
    } else if (varcmp("FCI_pricetotal", name)) {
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

// Sorts the family's ingredients into the nine tabs by type.
void RefrigeratorManager::Initialize(int unused)
{
    IngredientManager *manager = GetIngredientManager();
    if (manager) {
        const IngredientType *types[9];
        manager->GetIngredientTypes(types, 9);
        for (int tab = 0; tab < 9; tab++)
            mTabs[GetTabIndexFromIngID(*(const s16 *)types[tab])].Initialize(types[tab]);
        InventoryItems *inventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
        int count = inventory->CountItems();
        for (int i = 0; i < count; i++) {
            InventoryItem *item = inventory->GetItem(i);
            bool skip = false;
            if (item->GetCategory() == 2 && item->GetToken() == 0)
                skip = true;
            const InventoryTokens *held;
            if (!skip && item->IsFood() && (held = item->GetToken()) != 0) {
                u16 id = ((const u16 *)held)[7];
                if (id) {
                    const IngredientToken *token = manager->FindIngredientToken(id);
                    if (token) {
                        int tab = GetTabFromIng(token);
                        if (tab >= 0)
                            mTabs[tab].AddIngredient(token);
                    }
                }
            }
        }
    }
}
