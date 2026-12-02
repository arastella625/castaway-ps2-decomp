#ifndef GAME_STATEMACHINE_UIOBJECTBASE_H
#define GAME_STATEMACHINE_UIOBJECTBASE_H

#pragma interface

#include "common/StringFunctions.h"
#include "common/types.h"
#include "game/ui/core/UI2D.h"
#include "game/ui/core/UIAUDIO.h"

class ERC;

// Wii: UIObjectBase, the base of the UI wrappers the states own (Wrapper, the HUD targets).
// No base class, so the vptr is last: 0x84 on PS2. Every state that frees one calls slot 1
// through +0x84 with 3, a virtual delete. PS2 vtable 0x4BF770.
class UIObjectBase {
public:
    // The fields the 2D and audio inlines read; the Wii's are 4 further on, after its vptr,
    // and the flag is a byte there. Names ours.
    int mEnabled;            // 0x00  Wii +4
    u8 pad_0x4[0x18];
    UI2D *m2D;               // 0x1c  Wii +0x20
    u8 pad_0x20[4];
    UIAUDIO *mAudio;         // 0x24  Wii +0x28
    u8 pad_0x28[0x54];
    const char *mBankName;   // 0x7c  Wii +0x94, passed to both singletons
    u8 pad_0x80[4];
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

    // Wii keeps these as functions; PS2 inlines them (the PlazaStore constructors,
    // MODTarget::SetWarning, NV5Target::EnterToolMode). The return types are the Wii's.
    int Install2DObject(const char *name, u32 shader, int a)
    {
        if (mEnabled && m2D)
            return m2D->InstallEntry(name, shader, mBankName, a);
        return 0;
    }
    int InstallAudio(const char *name, u32 sound)
    {
        if (mEnabled && mAudio)
            return mAudio->InstallEntry(name, sound, mBankName);
        return 0;
    }
    int UnInstallAudio(const char *name)
    {
        if (mEnabled && mAudio)
            return mAudio->UnInstallEntry(name);
        return 0;
    }

    // Wii: varcmp, true when two variable names are equal. PS2 inlines it everywhere
    // (FCMTarget::SetVariable).
    static bool varcmp(const char *a, const char *b) { return strcmp(a, b) == 0; }
};

#endif
