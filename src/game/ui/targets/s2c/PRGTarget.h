#ifndef GAME_UI_TARGETS_S2C_PRGTARGET_H
#define GAME_UI_TARGETS_S2C_PRGTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: PRGTarget, a UI target (its strings say "PRG"). PS2 vtable 0x4CE130: the destructor
// (0x2B5CB0) stores it at +0x84; Update and Draw are UIObjectBase's. Names ours.
class PRGTarget : public UIObjectBase {
public:
    bool mLoaded;  // 0x88  Wii 0xA4, a byte: the destructor unloads the screen only when set
    u32 mFilter;   // 0x8c  Wii 0xA8, a button filter id

    virtual ~PRGTarget();                                          // 0x2B5CB0
    virtual void SetVariable(const char *name, const char *value); // 0x2C0678
    virtual int GetVariable(const char *name);                     // 0x2C0710
    virtual int GetLocalizable(const char *name);                  // 0x2B5E18

    void OnCancelKeyPressed(const char *name, const char *value); // 0x2C07F0
    void Shutdown();                                              // 0x2C0888
};

// Wii: PRG_CLOSE_MENU, a variable name kept in a pointer (the other names are literals).
extern const char *PRG_CLOSE_MENU; // 0x49987C

#endif
