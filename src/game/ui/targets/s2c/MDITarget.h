#ifndef GAME_UI_TARGETS_S2C_MDITARGET_H
#define GAME_UI_TARGETS_S2C_MDITARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"

class ERShader;
class UIDialog;

// Wii: MDITarget, the modeless dialogs in s2c ("MDI"). PS2 vtable 0x4CE2B0: Draw is UIObjectBase's.
// The fields are Wii's from +0xA4, with the byte flags as 4-byte bools. Names ours.
class MDITarget : public UIObjectBase {
public:
    // Wii: MDITarget::ModelessDialog, 0x24 bytes, one queued dialog: its strings, then two
    // pictures, each a shader or the ID of one still loading. Names ours.
    struct ModelessDialog {
        BString2 mBody;      // 0x00  "MDI_body"
        BString2 mTitle;     // 0x04  "MDI_title"
        ERShader *mShader;   // 0x08
        u32 mShaderID;       // 0x0c
        ERShader *mShader2;  // 0x10
        u32 mShader2ID;      // 0x14
        int mTime;           // 0x18  milliseconds left on screen
        f32 field_0x1c;      // 0x1c
        ModelessDialog *mNext; // 0x20

        ModelessDialog() {}
        inline ~ModelessDialog();
    };

    ModelessDialog *mText; // 0x88  Wii 0xA4, the queue; the first one is on screen
    int mCount;       // 0x8c  Wii 0xA8
    int mBoxHeight;   // 0x90  Wii 0xAC, Flash's "MDI_swf_boxHeight1"
    bool mLoaded;     // 0x94  Wii 0xB0, set when Flash asks "MDI_exists"
    bool mShown;      // 0x98  Wii 0xB1, cleared by "MDI_hide_callback"
    bool mTweening;   // 0x9c  Wii 0xB2, cleared by either callback
    bool mWantShown;  // 0xa0  Wii 0xB3

    MDITarget();                                                   // 0x2A9920
    virtual ~MDITarget();                                          // 0x2A9F28
    virtual void SetVariable(const char *name, const char *value); // 0x2BDF10
    virtual int GetVariable(const char *name);                     // 0x2AA078, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2BDFA0, a u16 *
    virtual void Update();                                         // 0x2AA1E0

    void SpawnModelessDialog(UIDialog *dialog); // 0x2AA430
    void SetupModelessDialog();                 // 0x2AA5F8, Wii's name
    bool IsDuplicate(const UIDialog *dialog);   // Wii's name, inlined on PS2
    void AddToList(ModelessDialog *dialog, bool first); // 0x2BE0B8, Wii's name
    void ShowModelessDialog();                  // 0x2BE0A0
    void HideModelessDialog();                  // 0x2BE0B0
    int CountModelessDialogs();                 // 0x2BE150
    void DeleteAllModelessDialogs();            // 0x2BE158
    inline void DeleteAllModelessDialogsInline();
    void CleanupModelessDialogs();              // 0x2BE238
};

#endif
