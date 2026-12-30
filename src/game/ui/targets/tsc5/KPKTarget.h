#ifndef GAME_UI_TARGETS_TSC5_KPKTARGET_H
#define GAME_UI_TARGETS_TSC5_KPKTARGET_H

#include "common/types.h"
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
    u8 pad_after_dialog[0x138 - 0x90 - sizeof(HelpDialog)];
    const u16 *mHeader;     // 0x138  the movie's KPK_header. Name ours.
    u8 pad_0x13c[0x340 - 0x13c];
    u16 mUserText[0x102];   // 0x340  its KPK_user_text. Name ours; the length is the gap's.
    bool mWaiting;          // 0x544  Wii 0x568, cleared when a command goes to the router
    u8 pad_0x548[0x8];
    const char *mCommand;   // 0x550  Wii 0x56C, the router command for accept and cancel

    virtual int GetLocalizable(const char *name); // 0x2EACB0, a u16 *
    void InvokeRouterAcceptCommand(); // 0x2EAD98
    void InvokeRouterCancelCommand(); // 0x2EADE0
    void CreateInvalidCodeDialog();   // 0x2EAE28
};

#endif
