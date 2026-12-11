#ifndef GAME_UI_TARGETS_S2C_ACTTARGET_H
#define GAME_UI_TARGETS_S2C_ACTTARGET_H

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

class BString2;
class ERShader;
class Interaction;

// Wii: ACTTarget, the HUD's queue of actions. Only what H2DTarget forwards to it.
class ACTTarget : public UIObjectBase {
public:
    void AddAction(const Interaction *action, const BString2 &name, u32 icon, ERShader *shader,
                   u32 insertGUID); // 0x295E50
    void RemoveAction(const Interaction *action); // 0x2962C0
};

#endif
