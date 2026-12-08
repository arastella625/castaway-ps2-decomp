#ifndef GAME_UI_TARGETS_TSC5_SVQTARGET_H
#define GAME_UI_TARGETS_TSC5_SVQTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: SVQTarget, the save-and-quit screen. PS2 vtable 0x4D3388: the destructor stores it;
// Draw is UIObjectBase's, and the other slots are the Wii's names in its order. The fields
// are only the ones the functions decompiled so far touch.
class SVQTarget : public UIObjectBase {
public:
    int mExists; // 0x88  set once the movie asks SVQ_exists; the name is ours
    u32 pad_0x8c[2];
    u32 mFilter;  // 0x94  Wii +0xB0, a button filter id the destructor pops. Name ours.
    u32 pad_0x98;
    UIDialog mDialog; // 0x9c  Wii +0xB8

    virtual ~SVQTarget(); // 0x2DAAC8
    virtual int GetVariable(const char *name); // a char *
    virtual int GetLocalizable(const char *name); // 0x2E7F38
    virtual void SetVariable(const char *a, const char *b);
    virtual void Update();
};

#endif
