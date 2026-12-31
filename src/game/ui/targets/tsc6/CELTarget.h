#ifndef GAME_UI_TARGETS_TSC6_CELTARGET_H
#define GAME_UI_TARGETS_TSC6_CELTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: CELTarget. PS2 vtable 0x4D6138: the destructor stores it; GetLocalizable, Update and
// Draw are UIObjectBase's. The fields are only the ones the functions decompiled so far touch.
class CELTarget : public UIObjectBase {
public:
    int mExists; // 0x88  Wii +0xA4, a byte: set once the movie asks CEL_exists; IsLoaded. Name ours

    CELTarget();          // 0x2F7FF0  CasSceneDefault::PlayClosingSequence news one
    virtual ~CELTarget(); // 0x2F8440
    virtual void SetVariable(const char *a, const char *b);
    virtual int GetVariable(const char *name); // a char *
    int IsLoaded(); // 0x2FC2E0  Wii's name
};

#endif
