#ifndef GAME_STATEMACHINE_UIOBJECTBASE_H
#define GAME_STATEMACHINE_UIOBJECTBASE_H

#pragma interface

#include "common/types.h"
#include "common/StringFunctions.h"

class ERC;

// Wii: UIObjectBase, the base of the UI wrappers the states own (Wrapper, the HUD targets).
// No base class, so the vptr is last: 0x84 on PS2. Every state that frees one calls slot 1
// through +0x84 with 3, a virtual delete. PS2 vtable 0x4BF770.
class UIObjectBase {
public:
    u8 pad_0x0[0x84];
    // vptr                   0x84

    // Inline: Wrapper's destructor (0x2717F0) ends with this vtable store. The out-of-line
    // copy is 0x2721A8.
    virtual ~UIObjectBase() {}
    virtual void SetVariable(const char *a, const char *b);
    virtual int GetVariable(const char *a);
    virtual int GetLocalizable(const char *a);
    virtual void Update();
    virtual void Draw(ERC *a);

    // Static helpers, in game/ui/core/UIObjectBase.cpp (Wii keeps them in ui/core). The
    // filter ids are AptViewer's; a command is an ECTRL_CMD, an int here so this header
    // needs no include.
    static void popAptButtonFilter(u32 id);                         // 0x279AB8
    static void removeCmdFromAptButtonFilter(u32 id, int cmd);      // 0x279AE8
    static u32 pushAptButtonFilterALL(const char *name);            // 0x279B18
    static int makeNumberString(int number, u16 *out);              // 0x279B98
    static int makeMoneyString(int amount, u16 *out, bool a);       // 0x279C18
    static int makePetPointString(int amount, u16 *out, bool a);    // 0x279C98
    static void doUIQDStringSubstitution(u16 *text);                // 0x279D18
    static void AptViewer_CallFunction(const char *a, char *b, const char *c, int d,
                                       const char *const *e);       // 0x279D38
    static u32 get_blank_shader_id();                               // 0x279D80
    static int play_error_sound();                                  // 0x279D90

    // Wii: varcmp, true when two variable names are equal. PS2 inlines it everywhere
    // (FCMTarget::SetVariable).
    static bool varcmp(const char *a, const char *b) { return strcmp(a, b) == 0; }
};

#endif
