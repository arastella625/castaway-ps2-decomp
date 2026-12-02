#ifndef GAME_UI_TARGETS_S2C_G2DTARGET_H
#define GAME_UI_TARGETS_S2C_G2DTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: G2DTarget, the game's dialog box in s2c ("G2D"). PS2 vtable 0x4CE650: Draw is
// UIObjectBase's. The Wii's byte flags are 4-byte bools here. Names ours.
class G2DTarget : public UIObjectBase {
public:
    bool mSpawned;      // 0x88  Wii 0xA4: IsG2DSpawned
    bool mActive;       // 0x8c  Wii 0xA5: IsG2DActive
    u8 pad_0x90[0x38];
    bool field_0xc8;    // 0xc8  Wii 0xCC: when clear, HideDialog clears field_0x138 too
    u8 pad_0xcc[0x64];
    int field_0x130;    // 0x130
    int field_0x134;    // 0x134
    int field_0x138;    // 0x138
    u8 pad_0x13c[0x10];
    int mState;         // 0x14c  3 while the dialog shows, 4 once it is hidden, 5 and 6 unloading

    virtual ~G2DTarget();                                          // 0x29BE88
    virtual void SetVariable(const char *name, const char *value); // 0x29C358
    virtual int GetVariable(const char *name);                     // 0x29C048, a char *
    virtual int GetLocalizable(const char *name);                  // 0x29C1D8, a u16 *
    virtual void Update();                                         // 0x29C760

    void HideDialog();                    // 0x2BB1F8
    void HideDialogRunCallbacks();        // 0x2BB248
    bool IsG2DActive() const;             // 0x2BB288
    bool IsG2DSpawned() const;            // 0x2BB290
    void PushAptButtonFilters();          // 0x2BB298
    void PushAptButtonFiltersForPlayer(); // 0x2BB2B8
};

// Wii: G2DDummyPrintf, a printf that does nothing; G2DTarget's error messages go to it.
void G2DDummyPrintf(const char *format, ...); // 0x2BAE68

#endif
