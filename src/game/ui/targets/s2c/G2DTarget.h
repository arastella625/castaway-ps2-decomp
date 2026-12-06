#ifndef GAME_UI_TARGETS_S2C_G2DTARGET_H
#define GAME_UI_TARGETS_S2C_G2DTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"

// Wii: G2DTarget, the game's dialog box in s2c ("G2D"). PS2 vtable 0x4CE650: Draw is
// UIObjectBase's. The Wii's byte flags are 4-byte bools here. Names ours.
class G2DTarget : public UIObjectBase {
public:
    bool mSpawned;      // 0x88  Wii 0xA4: IsG2DSpawned
    bool mActive;       // 0x8c  Wii 0xA5: IsG2DActive
    u8 pad_0x90[0x38];
    bool field_0xc8;    // 0xc8  Wii 0xCC: when clear, HideDialog clears field_0x138 too
    u8 pad_0xcc[0x50];
    // Five strings, not an array: the destructor frees each with its own call.
    BString2 field_0x11c; // 0x11c  Wii 0x11C
    BString2 field_0x120; // 0x120
    BString2 field_0x124; // 0x124
    BString2 field_0x128; // 0x128
    BString2 field_0x12c; // 0x12c
    int field_0x130;    // 0x130
    int field_0x134;    // 0x134
    int field_0x138;    // 0x138
    u8 pad_0x13c[0x10];
    int mState;         // 0x14c  3 while the dialog shows, 4 once it is hidden, 5 and 6 unloading
    UIReflow mReflow;   // 0x150  Wii 0x150
    u8 pad_0x168[0x2c];
    BString2 field_0x194; // 0x194  Wii 0x194

    // Wii: m_bInitComplete, a byte there; the destructor clears it.
    static bool m_bInitComplete; // 0x4997D8

    virtual ~G2DTarget();                                          // 0x29BE88
    virtual void SetVariable(const char *name, const char *value); // 0x29C358
    virtual int GetVariable(const char *name);                     // 0x29C048, a char *
    virtual int GetLocalizable(const char *name);                  // 0x29C1D8, a u16 *
    virtual void Update();                                         // 0x29C760

    void HideDialog();                    // 0x2BB1F8
    void UnloadUI();                      // 0x2BB428
    void HideDialogRunCallbacks();        // 0x2BB248
    bool IsG2DActive() const;             // 0x2BB288
    bool IsG2DSpawned() const;            // 0x2BB290
    void PushAptButtonFilters();          // 0x2BB298
    void PushAptButtonFiltersForPlayer(); // 0x2BB2B8
    void PopAptButtonFilters();           // 0x2BB2E8
};

// Wii: G2DDummyPrintf, a printf that does nothing; G2DTarget's error messages go to it.
void G2DDummyPrintf(const char *format, ...); // 0x2BAE68

#endif
