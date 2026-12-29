#ifndef GAME_UI_TARGETS_TSC5_KPKTARGET_H
#define GAME_UI_TARGETS_TSC5_KPKTARGET_H

#include "common/types.h"
#include "common/EGlobal.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialog.h"

// Wii: KPKTarget, the cheat code keypad (tsc5). Only the fields the decompiled functions touch
// are declared. The router commands were first named K2YTarget's from the name list, but Wii has
// the pair in both classes and these bodies read +0x550 and clear +0x544, which fit KPK's
// (Wii 0x56C and 0x568), not K2Y's (Wii 0xC0 and 0xBC); they also sit beside
// CreateInvalidCodeDialog in tsc5's code.
class KPKTarget : public UIObjectBase {
public:
    u8 pad_0x88[0x8];
    HelpDialog mDialog;     // 0x90  Wii +0xAC
    int mMaxLength;         // 0x130  Wii 0x154: the characters asked for. Name ours.
    u16 *mResult;           // 0x134  the typed code goes here when it is right. Name ours.
    const u16 *mHeader;     // 0x138  the movie's KPK_header. Name ours.
    bool (*mValidate)(const u16 *code); // 0x13c  whether the code is right. Name ours.
    u16 mTyped[0x100];      // 0x140  Wii 0x164, what has been typed. Name ours.
    u16 mUserText[0x100];   // 0x340  Wii 0x364, the movie's KPK_user_text: mTyped in groups.
    int mCursor;            // 0x540  Wii 0x564: where the cursor's text goes. Name ours.
    bool mWaiting;          // 0x544  Wii 0x568, cleared when a command goes to the router
    u32 pad_0x548;
    bool field_0x54c;       // 0x54c  Wii 0x56A: any length up to 8 is valid ("KPK_valid")
    const char *mCommand;   // 0x550  Wii 0x56C, the router command for accept and cancel
    bool mDone;             // 0x554  the keypad can close. Name ours.
    ELocString mPrompt;     // 0x558  Wii 0x574, shown after the text while it is short. Name ours.
    bool mNoGroups;         // 0x55c  Wii 0x578: the text isn't cut into fours. Name ours.

    virtual void SetVariable(const char *name, const char *value); // 0x2DD878
    virtual int GetVariable(const char *name);    // 0x2DDAA0, a char *
    virtual int GetLocalizable(const char *name); // 0x2EACB0, a u16 *
    void DrawUserText(class ERC *rc, const struct structDrawCBparams *params); // 0x2DDCA8
    void MakeDisplayString();         // 0x2DDFA0
    void InvokeRouterAcceptCommand(); // 0x2EAD98
    void InvokeRouterCancelCommand(); // 0x2EADE0
    void CreateInvalidCodeDialog();   // 0x2EAE28
};

#endif
