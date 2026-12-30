#ifndef GAME_UI_TARGETS_TSC5_LOADGAMETARGET_H
#define GAME_UI_TARGETS_TSC5_LOADGAMETARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/s2c/M2MTarget.h"

// Wii: LoadGameTarget, SaveGameTarget's counterpart. Its own fields are not read yet.
class LoadGameTarget : public UIObjectBase, public UIDialog, public M2MOwnedObject {
public:
    virtual ~LoadGameTarget();
    virtual void Update();
    void PerformLoad();                           // 0x2C79A8
    void BGCall_PerformLoad();                    // 0x2E22F0
    static void BGExec_PerformLoad(void *target); // 0x2E2338, a LoadGameTarget
};

#endif
