#ifndef GAME_UI_TARGETS_S2C_CSPTARGET_H
#define GAME_UI_TARGETS_S2C_CSPTARGET_H

#pragma interface

#include "game/statemachine/UIObjectBase.h"

class Neighbor;

// Wii: CSPTarget. Only what SetupJob uses.
class CSPTarget : public UIObjectBase {
public:
    u32 pad_0x88[4];
    int mJob;     // 0x98  Wii 0xB4: an index of CSP_JobIconIds, 4 for no icon. Name ours.
    int mIsMale;  // 0x9c  Wii byte 0xB8. Name ours.

    void SetupJob(Neighbor *neighbor); // 0x2BA808
};

#endif
