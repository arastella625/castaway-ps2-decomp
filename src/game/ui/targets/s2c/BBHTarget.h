#ifndef GAME_UI_TARGETS_S2C_BBHTARGET_H
#define GAME_UI_TARGETS_S2C_BBHTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"

// Wii: BBHTarget, the build/buy HUD. Its fields from +0x88 are Wii's from +0xA4: the four
// Wii byte flags are bools (4 bytes in this compiler), and from the price on PS2 is 0x10 less.
// The vtable is not checked yet. Field names are ours unless Wii's code names them.
class BBHTarget : public UIObjectBase {
public:
    bool mLoaded;          // 0x88  set by "BBH_loaded"; SetCurrentPrice does nothing before it
    bool mHUDActive;       // 0x8c  set by "BBH_show_callback"
    bool field_0x90;       // 0x90  cleared by both callbacks
    bool mBlackPolyHidden; // 0x94  ShowBuildBuyHUD sets it, HideBuildBuyHUD clears it
    int field_0x98;        // 0x98
    int mPrice[3];         // 0x9c  Wii SetCurrentPrice(int, int, int)
    int field_0xa8;        // 0xa8
    bool mSellingPig;      // 0xac  Wii SetSellingPig(bool)
    int field_0xb0;        // 0xb0
    int mMode;             // 0xb4  Wii eBBHMode
    int mNextMode;         // 0xb8  SetBBHMode stores it; modes are 0 to 9
    int field_0xbc;        // 0xbc
    UIReflow mReflow;      // 0xc0

    virtual void SetVariable(const char *name, const char *value); // 0x2B9428
    virtual int GetVariable(const char *name);                     // 0x2B9508, returns a char *

    void SetCurrentPrice(int a, int b, int c); // 0x2B9570
    u32 IsBuildBuyHUDActive() const;
    void ShowBuildBuyHUD();                    // 0x2B9740
    void HideBuildBuyHUD();                    // 0x2B9788
    void SetSellingPig(bool sellingPig);       // 0x2B98B8
    void SetBBHMode(u32 mode);                 // 0x2B98D0, Wii's parameter is the enum eBBHMode
    void ReflowIconAnimation(int icon, int mode, char *animation); // 0x2B9A10
    bool ShowCloneToolCallout();               // 0x2B9AF0, false in modes 3 and 6
};

#endif
