#ifndef GAME_UI_TARGETS_S2C_BBHTARGET_H
#define GAME_UI_TARGETS_S2C_BBHTARGET_H

#pragma interface

#include "common/types.h"
#include "common/EVec2.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"
#include "game/ui/targets/s2c/FCMTarget.h"
#include "game/UIDB.h"
#include "game/simulator/core/Lot.h"
#include "game/ui/core/MoneyString.h"

// Wii: BBHTarget, the build/buy HUD. Its fields from +0x88 are Wii's from +0xA4: the four
// Wii byte flags are bools (4 bytes in this compiler), and from the price on PS2 is 0x10 less.
// The vtable is not checked yet. Field names are ours unless Wii's code names them.
// The funds UpdateBuildBuyHUD last showed. Wii: its static local recordOfDollars; here a
// global with our name, so the rebuild can place it.
extern int gBBHRecordOfDollars; // 0x4997D4

// Wii: BBHPriceInfo, what SetCurrentPriceAndShaderID shows: the three numbers go to
// SetCurrentPrice and the flag picks the second icon set. Field names ours.
struct BBHPriceInfo {
    int mPrice[3]; // 0x0
    bool mToolSet; // 0xc

    BBHPriceInfo()
    {
        mPrice[0] = 0;
        mPrice[1] = 0;
        mPrice[2] = -1;
        mToolSet = false;
    }
    // What PCTTarget::PickedUpObject builds, without setting mPrice[2].
    BBHPriceInfo(int price, int b, bool toolSet)
    {
        mToolSet = toolSet;
        mPrice[0] = price;
        mPrice[1] = b;
    }
};

class BBHTarget : public UIObjectBase {
public:
    bool mLoaded;          // 0x88  set by "BBH_loaded"; SetCurrentPrice does nothing before it
    bool mHUDActive;       // 0x8c  set by "BBH_show_callback"
    bool field_0x90;       // 0x90  cleared by both callbacks
    bool mBlackPolyHidden; // 0x94  ShowBuildBuyHUD sets it, HideBuildBuyHUD clears it
    int field_0x98;        // 0x98
    int mPrice;            // 0x9c  Wii SetCurrentPrice(int, int, int). Names ours, all three.
    int mCount;            // 0xa0  how many are bought at once
    int mPriceEach;        // 0xa4  shown in place of mPrice / mCount unless it is negative
    int mToolSet;          // 0xa8  Wii 0xB8, the first index of ToolStates. Name ours.
    bool mSellingPig;      // 0xac  Wii SetSellingPig(bool)
    int field_0xb0;        // 0xb0
    int mMode;             // 0xb4  Wii eBBHMode
    int mNextMode;         // 0xb8  SetBBHMode stores it; modes are 0 to 9
    FCMTarget *mFireCodeMeter; // 0xbc  Wii 0xC8, deleted with the HUD
    UIReflow mReflow;      // 0xc0

    BBHTarget(bool a); // 0x296958
    virtual ~BBHTarget();                                          // 0x297068
    virtual void SetVariable(const char *name, const char *value); // 0x2B9428
    virtual int GetVariable(const char *name);                     // 0x2B9508, returns a char *
    virtual int GetLocalizable(const char *name);                  // 0x2971E8, a u16 *
    virtual void Update();                                         // 0x2972E8

    void SetCurrentPrice(int a, int b, int c); // 0x2B9570
    u32 IsBuildBuyHUDActive() const;
    u32 IsBuildBuyHUDActiveInline() const { return mHUDActive; }
    // Wii's name. No price info hides the price.
    void SetCurrentPriceAndShaderID(BBHPriceInfo *price, u32 shader); // 0x2974B8
    void ShowBuildBuyHUD();                    // 0x2B9740
    void HideBuildBuyHUD();                    // 0x2B9788
    void ShowBuildBuyHUDInline()
    {
        AptViewer_CallFunction("hideBlackPoly", 0, 0, 0, 0);
        mBlackPolyHidden = true;
    }
    // Inline where PCTTarget calls it; the out-of-line copy calls this.
    void HideBuildBuyHUDInline()
    {
        AptViewer_CallFunction("showBlackPoly", 0, 0, 0, 0);
        mBlackPolyHidden = false;
    }
    // The funds text, refreshed when the funds change, and the fire code meter. Inline in
    // PCTTarget::Update; the out-of-line copy repeats the body.
    void UpdateBuildBuyHUD();                  // 0x2B97D0
    void UpdateBuildBuyHUDInline()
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
    void SetSellingPig(bool sellingPig);       // 0x2B98B8
    // Inline in PCTTarget's callbacks.
    void SetSellingPigInline(bool sellingPig)
    {
        if (sellingPig != mSellingPig)
            mSellingPig = sellingPig;
    }
    void SetBBHModeInline(u32 mode)
    {
        if (mode < 10)
            mNextMode = mode;
    }
    // The "BBH_item" icon's shader; 0, and modes 6 to 8, show the blank one.
    void SetCurrentShader(u32 shader);         // 0x2B9660
    void SetBBHMode(u32 mode);                 // 0x2B98D0, Wii's parameter is the enum eBBHMode
    void ReflowIconsOpen();                    // 0x2B98E8
    void ReflowPriceWidgets();                 // 0x297630
    void ReflowIconAnimation(int icon, int mode, char *animation); // 0x2B9A10
    void UpdateCornerIcon();                   // 0x297B70
    bool ShowCloneToolCallout();               // 0x2B9AF0, false in modes 3 and 6
    // Wii: the size of text set at the given point size, within the given bounds.
    void MakeBBHPriceInfoString(u16 *text); // 0x2978E0
    EVec2 GetOptionTextSize(u16 *text, EVec2 origin, EVec2 bounds, f32 size); // 0x297798
    void ReflowToolNameGadget(u16 *name);      // 0x2B95B8
    class ELocString GetCurrentToolName();     // 0x297A18
};

// Wii: the build/buy icon tables. ToolStates[set][mode][icon] is an index into
// IconStateNames; SwfNameTable holds each of the five icons' Flash names.
extern int ToolStates[][10][5];       // 0x4CE848
extern const char *IconStateNames[];  // 0x499758
extern const char *SwfNameTable[5];   // 0x4997C0

#endif
