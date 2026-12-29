#ifndef GAME_UI_TARGETS_S2C_G2DTARGET_H
#define GAME_UI_TARGETS_S2C_G2DTARGET_H

#pragma interface

#include "common/EVec2.h"
#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"

class UIDialog;

// Wii: G2DDummyPrintf, a printf that does nothing; G2DTarget's error messages go to it.
void G2DDummyPrintf(const char *format, ...); // 0x2BAE68

// Wii: G2DTarget, the game's dialog box in s2c ("G2D"). PS2 vtable 0x4CE650: Draw is
// UIObjectBase's. The Wii's byte flags are 4-byte bools here. Names ours.
class G2DTarget : public UIObjectBase {
public:
    bool mSpawned;      // 0x88  Wii 0xA4: IsG2DSpawned
    bool mActive;       // 0x8c  Wii 0xA5: IsG2DActive
    bool field_0x90;    // 0x90  Wii 0xA6: Update does nothing without it
    bool field_0x94;    // 0x94  Wii 0xA7, set when the box starts to fade out
    int mFrames;        // 0x98  Wii 0xA8: frames the dialog has shown, up to 45
    bool field_0x9c;    // 0x9c  Wii 0xAC: 45 frames have passed
    UIDialog *mPendingDialog; // 0xa0  Wii 0xB0: shown when this one is gone; ServiceG2DShutdown is
                              //       busy while there is one
    int field_0xa4;     // 0xa4
    int mNumButtons;    // 0xa8  Wii 0xB8: CheckPlayerInput is whether it is non-zero
    int mFirstSelection; // 0xac  Wii 0xBC, the dialog's field_0x4
    int field_0xb0;     // 0xb0
    int mSelection;     // 0xb4  Wii 0xC4: the highlighted button, 0 to 2
    int field_0xb8;     // 0xb8
    bool field_0xbc;    // 0xbc  Wii 0xC9: the time limit counts without the debug option too
    bool mTimedOut;     // 0xc0  Wii 0xCA
    int field_0xc4;     // 0xc4
    bool field_0xc8;    // 0xc8  Wii 0xCC: when clear, HideDialog drops the closed callback too
    int field_0xcc;     // 0xcc
    ERShader *mPicture; // 0xd0  the dialog's three shaders, if it gave them itself. Names ours.
    ERShader *mIcon;    // 0xd4
    ERShader *mIconBackground; // 0xd8
    s16 mPictureHeight; // 0xdc  the dialog's; names ours
    s16 mPictureWidth;  // 0xde
    u32 mBoxHeight1;    // 0xe0  Wii 0xE0, G2D_swf_boxHeight1 less 0x28
    int mBoxHeight3;    // 0xe4  Wii 0xE4, G2D_swf_boxHeight3
    // The layout CalculateBackgroundSize works out, in stage pixels. Names ours.
    f32 mOptionWidth;     // 0xe8  Wii 0xE8, CalculateMaxOptionWidth's
    EVec2 mTitleSize;     // 0xec  its height is G2D_swf_boxHeight2, passed as an int
    EVec2 mBoxSize;       // 0xf4
    EVec2 mBodySize;      // 0xfc
    EVec2 mPictureSize;   // 0x104
    EVec2 mBodyPosition;  // 0x10c
    EVec2 field_0x114;    // 0x114
    // Five strings, not an array: the destructor frees each with its own call.
    BString2 field_0x11c; // 0x11c  Wii 0x11C
    BString2 field_0x120; // 0x120
    BString2 field_0x124; // 0x124
    BString2 field_0x128; // 0x128
    BString2 field_0x12c; // 0x12c
    // The dialog's three callbacks; each Execute call takes one and runs it once.
    CBFunctor1<int> *mSelectionCallback;  // 0x130  Wii 0x130
    CBFunctor0 *mZeroInputCallback;       // 0x134
    CBFunctor0 *mDialogClosedCallback;    // 0x138
    u32 mFilter;        // 0x13c  the button filter PopAptButtonFilters pops; -1 for none. Name ours.
    f32 mTimeLimit;     // 0x140  Wii too, in seconds
    f32 mTimeLeft;      // 0x144
    int mPlayerNumber;  // 0x148  Wii too: goes to PlayerNumber in the UIDB; -1 for none
    int mState;         // 0x14c  3 while the dialog shows, 4 once it is hidden, 5 and 6 unloading
    UIReflow mReflow;   // 0x150  Wii 0x150
    int mAnalogNavigation; // 0x168  the UIDB's DisableAnalogNavigation from before the dialog. Name ours.
    int mButtonSelected[3]; // 0x16c  Wii 0x16C: what Flash was last told, per button; 2 for nothing
    int field_0x178[3];     // 0x178
    int field_0x184[3];     // 0x184
    f32 mBodyHeight;      // 0x190  the first part of a text split around the picture. Name ours.
    BString2 field_0x194; // 0x194  Wii 0x194, the second part
    EVec2 mBody2Size;     // 0x198  names ours
    EVec2 mBody2Position; // 0x1a0

    // Wii: m_bInitComplete, a byte there; the destructor clears it.
    static bool m_bInitComplete; // 0x4997D8

    G2DTarget();                                                   // 0x29B6B0
    virtual ~G2DTarget();                                          // 0x29BE88
    virtual void SetVariable(const char *name, const char *value); // 0x29C358
    virtual int GetVariable(const char *name);                     // 0x29C048, a char *
    virtual int GetLocalizable(const char *name);                  // 0x29C1D8, a u16 *
    virtual void Update();                                         // 0x29C760

    void ReflowButtonSelection();         // 0x2BB0F8
    inline void ReflowButtonSelectionInline(); // SetupWidgets' copy
    void HideDialog();                    // 0x2BB1F8
    // The s2c unity inlines these two into UIDialog::HideDialog and ServiceG2DShutdown and
    // also keeps the out-of-line copies, which call them.
    void HideDialogInline()
    {
        if (mState != 3) {
            G2DDummyPrintf("G2DTarget::HideDialog - can only hide when dialog is visible");
            return;
        }
        if (!field_0xc8)
            mDialogClosedCallback = 0;
        mSelectionCallback = 0;
        mZeroInputCallback = 0;
        mState = 4;
    }
    void HideDialogRunCallbacksInline()
    {
        if (mState != 3) {
            G2DDummyPrintf("G2DTarget::HideDialogRunCallbacks - can only hide when dialog is not visible");
            return;
        }
        mState = 4;
    }
    void UnloadUI();                      // 0x2BB428
    void HideDialogRunCallbacks();        // 0x2BB248
    bool IsG2DActive() const;             // 0x2BB288
    bool IsG2DSpawned() const;            // 0x2BB290
    // Inline in the s2c unity's callers (O2TTarget::ShowHelp); the Wii calls them.
    bool IsG2DActiveInline() const { return mActive; }
    bool IsG2DSpawnedInline() const { return mSpawned; }
    void PushAptButtonFilters();          // 0x2BB298
    void PushAptButtonFiltersForPlayer(); // 0x2BB2B8
    void PopAptButtonFilters();           // 0x2BB2E8
    void ExecuteSelectionCallback(int selection); // 0x2BB338
    void ExecuteZeroInputCallback();              // 0x2BB370
    void ExecuteDialogClosedCallback();           // 0x2BB3A8
    void SpawnDialog(UIDialog *dialog);           // 0x29C9E0
    // Wii's names.
    void UnloadDialog();                          // 0x29DFE0
    void SetShaders(UIDialog *dialog);            // 0x29E188
    void SetupDialogData(UIDialog *dialog);       // 0x29E448
    void CalculateBackgroundSize();               // 0x29CD40
    void CalculateBody1AndBody2();                // 0x29D228
    void SetupWidgets();                          // 0x29D9C8
    f32 CalculateMaxOptionWidth();                // 0x29D6A0
    bool HasPendingTransition() const { return mState != 0 && mState != 3; } // inlined on PS2
    bool CheckPlayerInput(const char *name) const; // 0x2BB490
    bool ServiceG2DShutdown();                    // 0x2BB4A0
    EVec2 GetOptionTextSize(u16 *text, f32 fontSize, EVec2 origin, EVec2 bounds); // 0x29D880
};

// Wii: G2D_buttonN_Table, the Flash names of the three buttons.
extern const char *G2D_buttonN_Table[3]; // 0x4997E0

#endif
