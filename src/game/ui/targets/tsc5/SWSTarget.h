#ifndef GAME_UI_TARGETS_TSC5_SWSTARGET_H
#define GAME_UI_TARGETS_TSC5_SWSTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: SWSTarget, the Sim switcher (screen 0x4C). PS2 vtable 0x4D33C8, which its destructor
// stores. Only the fields the destructor touches.
class SWSTarget : public UIObjectBase {
public:
    u32 pad_0x88[0x4b];
    BString2 mNames[6]; // 0x1b4  Wii +0x1C8; the destructor frees them in a loop. Name ours.

    virtual ~SWSTarget();                                          // 0x2D8DC8
    virtual void SetVariable(const char *name, const char *value); // 0x2D8F70
    virtual int GetVariable(const char *name);                     // 0x2D9280, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2D94A0, a u16 *
    virtual void Update();                                         // 0x2D9630

    void PopControllerButtonFilter();     // 0x2E7BF0
    void CleanupSimSwitcherAllocations(); // 0x2E7A70
};

#endif
