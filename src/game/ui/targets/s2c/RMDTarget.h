#ifndef GAME_UI_TARGETS_S2C_RMDTARGET_H
#define GAME_UI_TARGETS_S2C_RMDTARGET_H

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: RMDTarget, a model viewer panel in s2c ("RMD"). Its vtable is not found yet, so only the
// plain members matched are declared. Names ours.
class RMDTarget : public UIObjectBase {
public:
    u8 pad_0x88[0x4];
    int mTweenState;  // 0x8c  Wii 0xA8: 0 hidden, 1 showing, 2 shown, 3 hiding

    void StartShowTween(); // 0x2C1078
    void StartHideTween(); // 0x2C1148
};

#endif
