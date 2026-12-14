#ifndef GAME_UI_TARGETS_TSC6_ENDGAMECREDITSMANAGER_H
#define GAME_UI_TARGETS_TSC6_ENDGAMECREDITSMANAGER_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: EndGameCreditsManager, the end-of-game credits. PS2 vtable 0x4D60F8, which its
// destructor stores. No fields of its own are known.
class EndGameCreditsManager : public UIObjectBase {
public:
    virtual ~EndGameCreditsManager();                              // 0x2F8A00
    virtual void SetVariable(const char *name, const char *value); // 0x2FC548
    virtual int GetVariable(const char *a);                        // 0x2FC2E8
};

#endif
