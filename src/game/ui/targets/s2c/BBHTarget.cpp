#include "game/ui/targets/s2c/BBHTarget.h"
#include "game/ui/targets/s2c/FCMTarget.h"
#include "common/StringFunctions.h"
#include "game/AptParagraph.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/UIDB.h"
#include "game/simulator/core/Lot.h"
#include "game/ui/core/MoneyString.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "common/eastl.h"

// Wii also reflows its widescreen widgets on "BBH_loaded" and "BBH_show_callback" and rumbles
// on one more name; PS2 keeps only the flags, the hide and the icon animation.
BBHTarget::~BBHTarget()
{
    delete mFireCodeMeter;
    mFireCodeMeter = 0;
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x2e);
    UIObjectBaseClean();
}

void BBHTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp(name, "BBH_loaded") == 0) {
        mLoaded = true;
    } else if (strcmp("BBH_show_callback", name) == 0) {
        field_0x90 = false;
        mHUDActive = true;
    } else if (strcmp("BBH_hide_callback", name) == 0) {
        field_0x90 = false;
        mReflow.ResetVisibility("BBH", false);
        mHUDActive = false;
    } else if (strncmp("BBH_icon_closed_", name, 0x10) == 0) {
        ReflowIconAnimation(AtoI(name + 0x10), mMode, "open");
    }
}

// PS2 drops the Wii's third string; the undo callout's text is the PS2 one. The two compares
// take their arguments in opposite orders, as the game's calls do.
int BBHTarget::GetLocalizable(const char *name)
{
    u16 text[0x2000];
    memset(text, 0, sizeof(text));
    if (UIObjectBase::varcmp(name, "BBH_mode")) {
        ewcscpy(text, GetCurrentToolName());
        ReflowToolNameGadget(text);
    } else if (UIObjectBase::varcmp("BBH_callout_undo", name)) {
        ewcscpy(text, _globals.GetNewUIString("bb_hud_undo_ps2", 0));
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    return (int)result;
}

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

int BBHTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("BBH_exists", name) == 0)
        strcpy(result, sLoaded);
    strlen(result);
    return (int)result;
}

void BBHTarget::SetCurrentPrice(int a, int b, int c)
{
    if (!mLoaded)
        return;
    if (mPrice == a && mCount == b && mPriceEach == c)
        return;
    mPrice = a;
    mCount = b;
    mPriceEach = c;
}

u32 BBHTarget::IsBuildBuyHUDActive() const
{
    return mHUDActive;
}

void BBHTarget::ShowBuildBuyHUD()
{
    AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
    mBlackPolyHidden = true;
}

void BBHTarget::HideBuildBuyHUD()
{
    HideBuildBuyHUDInline();
}

// Two signed tests on the mode, not GCC's folded range check: written as a nested if and a
// goto, which also puts the shader's install first.
void BBHTarget::SetCurrentShader(u32 shader)
{
    if (shader) {
        if (mMode < 9)
            if (mMode >= 6)
                goto blank;
        Install2DObject("BBH_item", shader, 0);
        return;
    blank:
        Install2DObject("BBH_item", 0x9f93ff74, 0);
    } else {
        Install2DObject("BBH_item", 0x9f93ff74, 0);
    }
}

// The same body as UpdateBuildBuyHUDInline, written out: calling the inline here gives addiu
// where the game builds the string's stack address with ori.
void BBHTarget::UpdateBuildBuyHUD()
{
    int funds = GetSimulator()->GetFunds();
    if (gBBHRecordOfDollars != funds) {
        StackString2<256> text;
        GetMoneyString(funds, text, MONEY_STRING_0);
        UIDB::UIDBSetString("simoleons", text.c_str());
    }
    if (funds != gBBHRecordOfDollars) {
        gBBHRecordOfDollars = funds;
        mReflow.ResetFontSizeOverride("BBH_money", 0xc);
        mReflow.ResetFontSizeOverride("BBH_PlayerMoney_Text", 0xc);
    }
    if (mLoaded && mBlackPolyHidden)
        mFireCodeMeter->UpdateFireCodeMeter();
}

void BBHTarget::SetSellingPig(bool sellingPig)
{
    if (sellingPig != mSellingPig)
        mSellingPig = sellingPig;
}

void BBHTarget::SetBBHMode(u32 mode)
{
    if (mode < 10)
        mNextMode = mode;
}

// A mode change closes the five icons in the old mode and shows the mode's callouts; otherwise
// the icons open again in the current mode.
void BBHTarget::ReflowIconsOpen()
{
    int i;
    if (mMode != mNextMode) {
        for (i = 0; i < 5; i++)
            ReflowIconAnimation(i, mMode, "close");
        mMode = mNextMode;
        mReflow.ResetFontSizeOverride("BBH_mode", 0x10);
        mReflow.ResetVisibility("BBH_callout_R2", ShowCloneToolCallout());
        if (mMode == 2)
            mReflow.ResetVisibility("BBH_callout_undo", true);
        else
            mReflow.ResetVisibility("BBH_callout_undo", false);
    } else {
        for (i = 0; i < 5; i++)
            ReflowIconAnimation(i, mMode, "opened");
    }
    UpdateCornerIcon();
}

// The icon's animation is "<animation>_<state>", the state looked up for the tool set, the mode
// and the icon.
void BBHTarget::ReflowIconAnimation(int icon, int mode, char *animation)
{
    char name[0x40];
    strcpy(name, animation);
    strcat(name, "_");
    strcat(name, IconStateNames[ToolStates[mToolSet][mode][icon]]);
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id(SwfNameTable[icon]);
    mReflow.Reflow_SwfAnimation(name);
    mReflow.SubmitReflowBlock();
}

#ifdef NON_MATCHING
// 9 of 10 words: the game loads the mode into a0 (this is dead), keeps 6 in v1 and sets the
// true result in the second branch's delay slot so both paths share one jr; every spelling
// here loads into v1 and returns from two places. Tried: this switch, || with an early
// return, || into a local, a switch into a local with a default, if/else into a local, and
// `mMode != 3 && mMode != 6` (7 of 8).
bool BBHTarget::ShowCloneToolCallout()
{
    switch (mMode) {
    case 3:
    case 6:
        return false;
    }
    return true;
}
#endif

// Widens the tool name's background to the name's width plus 48.
void BBHTarget::ReflowToolNameGadget(u16 *name)
{
    int width = (int)GetOptionTextSize(name, EVec2(0.0f, 0.0f), EVec2(640.0f, 488.0f), 16.0f).x;
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("BBH_toolname_background2");
    mReflow.Reflow_W(width + 0x30);
    mReflow.SubmitReflowBlock();
}

// Fades the HUD in when it was asked for and is not up, or when the mode changed, and out when
// it was put away; field_0x90 holds off the next change until the tween's callback.
void BBHTarget::Update()
{
    if (!mLoaded || field_0x90)
        return;
    if ((mBlackPolyHidden && !mHUDActive) || mMode != mNextMode) {
        mReflow.OpenReflowBlock();
        mReflow.Reflow_Id("BBH");
        mReflow.Reflow_Visibility(true);
        mReflow.Reflow_Id("BBH_price");
        mReflow.Reflow_FontSizeOverride(0xc);
        if (mMode == 2) {
            mReflow.Reflow_Id("BBH_callout_undo");
            mReflow.Reflow_Visibility(true);
        } else {
            mReflow.Reflow_Id("BBH_callout_undo");
            mReflow.Reflow_Visibility(false);
        }
        mReflow.SubmitReflowBlock();
        mReflow.OpenTweenBlock("BBH", 100, 0, "BBH_show_callback");
        mReflow.Tween_Alpha(0xff);
        mReflow.SubmitTweenBlock();
        mSellingPig = false;
        field_0x90 = true;
        mFireCodeMeter->ShowFireCodeMeter();
        ReflowIconsOpen();
        ReflowPriceWidgets();
    } else if (!mBlackPolyHidden && mHUDActive) {
        mReflow.OpenTweenBlock("BBH", 100, 0, "BBH_hide_callback");
        mReflow.Tween_Alpha(0);
        mReflow.SubmitTweenBlock();
        field_0x90 = true;
        mFireCodeMeter->HideFireCodeMeter();
    }
}

EVec2 BBHTarget::GetOptionTextSize(u16 *text, EVec2 origin, EVec2 bounds, f32 fontSize)
{
    MEASURE_TEXT(text, origin, bounds, fontSize)
}

// The price by mode: 3 to 5 show "<each> x <count> = <total>", the total in colour when the
// tribe can't pay it; 6 to 8 the total; 0 to 2 and 9 the total only with a tool set.
void BBHTarget::MakeBBHPriceInfoString(u16 *text)
{
    switch (mMode) {
    case 0:
    case 1:
    case 2:
    case 9:
        if (mToolSet)
            makeMoneyString(mPrice, text, true);
        break;
    case 6:
    case 7:
    case 8:
        makeMoneyString(mPrice, text, true);
        break;
    case 3:
    case 4:
    case 5: {
        u16 number[0x800];
        memset(number, 0, sizeof(number));
        int each = 0;
        if (mPriceEach >= 0)
            each = mPriceEach;
        else if (mCount > 0)
            each = mPrice / mCount;
        makeMoneyString(each, number, true);
        ewcscpy(text, number);
        ewcscat(text, (const u16 *)" \0x\0 \0");
        makeNumberString(mCount, number);
        ewcscat(text, number);
        ewcscat(text, (const u16 *)" \0=\0 \0");
        UISimulatorSupport::MakeCatalogMoneyString(number, mPrice, GetSimulatorFunds() < mPrice);
        ewcscat(text, number);
        break;
    }
    }
}

// Shows a price and what it is for. The icons whose state depends on the tool set close, to
// open again in their new one. A price that drops to 0 sets field_0x98.
void BBHTarget::SetCurrentPriceAndShaderID(BBHPriceInfo *price, u32 shader)
{
    int toolSet = 0;
    if (price) {
        if (mPrice && !price->mPrice[0])
            field_0x98 = 1;
        if (price->mToolSet)
            toolSet = 1;
        SetCurrentPrice(price->mPrice[0], price->mPrice[1], price->mPrice[2]);
    } else {
        SetCurrentPrice(0, 0, -1);
    }
    if (mToolSet != toolSet) {
        for (int i = 0; i < 5; i++) {
            if (ToolStates[0][mMode][i] != ToolStates[1][mMode][i])
                ReflowIconAnimation(i, mMode, "close");
        }
        if (mToolSet)
            UIAUDIO::Instance()->PlaySound(0x80E1A9CD);
        mToolSet = toolSet;
    }
    SetCurrentShader(shader);
    ReflowPriceWidgets();
}

// The price's background is stretched to the text: turned a quarter, its height is the width.
void BBHTarget::ReflowPriceWidgets()
{
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("BBH_price");
    mReflow.Reflow_FontSizeOverride(0xc);
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    MakeBBHPriceInfoString(text);
    EVec2 size = GetOptionTextSize(text, EVec2(0.0f, 0.0f), EVec2(640.0f, 488.0f), 14.0f);
    int half = (int)(size.x * 0.5f);
    SimsAptFreeFunc(text);
    int width = half + 8;
    mReflow.Reflow_Id("BBH_pricebg_center");
    mReflow.Reflow_Rotation(0.0f);
    mReflow.Reflow_X(width + 0x5e);
    mReflow.Reflow_H(width * 2);
    mReflow.Reflow_Rotation(90.0f);
    mReflow.Reflow_Id("BBH_pricebg_endcap");
    mReflow.Reflow_X(width * 2 + 0x66);
    mReflow.Reflow_Id("BBH_PlayerMoney_Text");
    mReflow.Reflow_FontSizeOverride(0xc);
    mReflow.SubmitReflowBlock();
}

ELocString BBHTarget::GetCurrentToolName()
{
    switch (mMode) {
    case 0:
        return _globals.GetPDAString("cat_mode_place");
    case 1:
        return _globals.GetPDAString("cat_mode_place_hut");
    case 2:
        return _globals.GetPDAString("cat_mode_grab");
    case 3:
        return _globals.GetPDAString("cat_tool_wall");
    case 4:
        return _globals.GetPDAString("cat_tool_floor");
    case 5:
        return _globals.GetPDAString("cat_tool_wallpaper");
    case 6:
        return _globals.GetPDAString("cat_tool_wall_remove");
    case 7:
        return _globals.GetPDAString("cat_tool_floor_remove");
    case 8:
        return _globals.GetPDAString("cat_tool_wallpaper_remove");
    case 9:
        return _globals.GetPDAString("cat_tool_object_clone");
    }
    ELocString none = { 0 };
    return none;
}

BBHTarget::BBHTarget(bool a)
    : mLoaded(false), mHUDActive(false), field_0x90(false), mBlackPolyHidden(false), field_0x98(0),
      mPrice(0), mPriceEach(-1), mToolSet(0), field_0xb0(a)
{
    UI_OBJECT_FUNCTORS(BBHTarget);
    mBankName = "BBH";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("BBH_exists");
    InstallSetVariableCommand("BBH_show_callback");
    InstallSetVariableCommand("BBH_hide_callback");
    InstallSetVariableCommand("BBH_loaded");
    InstallSetVariableCommand("BBH_icon_closed_0");
    InstallSetVariableCommand("BBH_icon_closed_1");
    InstallSetVariableCommand("BBH_icon_closed_2");
    InstallSetVariableCommand("BBH_icon_closed_3");
    InstallSetVariableCommand("BBH_icon_closed_4");
    InstallGetLocalizableCommand("BBH_price");
    InstallGetLocalizableCommand("BBH_money");
    InstallGetLocalizableCommand("BBH_mode");
    InstallGetLocalizableCommand("BBH_callout_undo");
    Install2DObject("BBH_item", 0x9F93FF74, 0);
    Install2DObject("BBH_icon_tool", 0xD2205195, 0);
    Install2DObject("BBH_icon_backdrop", 0xC0842815, 0);
    Install2DObject("BBH_item_backdrop", 0xB19CCFE1, 0);
    Install2DObject("BBH_puck", 0x1F66C995, 0);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x2E);
    mFireCodeMeter = new FCMTarget;
    mSellingPig = false;
    mMode = 0;
    mNextMode = 0;
}

// Wii's name. The icon for the mode, turned by 90 degrees in two of them.
void BBHTarget::UpdateCornerIcon()
{
    switch (mMode) {
    case 0:
        Install2DObject("BBH_icon_tool", 0x487AEAEB, 0);
        break;
    case 1:
        Install2DObject("BBH_icon_tool", 0x7A3C8D7F, 0);
        break;
    case 2:
        Install2DObject("BBH_icon_tool", 0x487AEAEB, 0);
        break;
    case 3:
        Install2DObject("BBH_icon_tool", 0x2432B84D, 0);
        break;
    case 4:
        Install2DObject("BBH_icon_tool", 0xD9AF5BB5, 0);
        break;
    case 5:
        Install2DObject("BBH_icon_tool", 0x17EC8873, 0);
        break;
    case 6:
        Install2DObject("BBH_icon_tool", 0xF3217510, 0);
        break;
    case 7:
        Install2DObject("BBH_icon_tool", 0xCCA26531, 0);
        break;
    case 8:
        Install2DObject("BBH_icon_tool", 0x8351FB23, 0);
        break;
    case 9:
        Install2DObject("BBH_icon_tool", 0xECF4D019, 0);
        break;
    }
    mReflow.OpenReflowBlock();
    mReflow.Reflow_Id("BBH_item");
    if (mMode == 5 || mMode == 8)
        mReflow.Reflow_Rotation(-90.0f);
    else
        mReflow.Reflow_Rotation(0.0f);
    mReflow.SubmitReflowBlock();
}
