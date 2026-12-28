#include "game/ui/targets/s2c/INGTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/simulator/core/cXObject.h"
#include "game/statemachine/StateMachineFlow.h"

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
