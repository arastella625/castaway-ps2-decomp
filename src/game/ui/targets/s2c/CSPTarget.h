#ifndef GAME_UI_TARGETS_S2C_CSPTARGET_H
#define GAME_UI_TARGETS_S2C_CSPTARGET_H

#pragma interface

#include "game/statemachine/UIObjectBase.h"

class Neighbor;

// Wii: CSPTarget. Only what SetupJob uses.
class CSPTarget : public UIObjectBase {
public:
    // Wii: CSPTarget::eTabs. Names of the values ours.
    enum eTabs { kTab0, kTab1, kTab2 };

    u32 pad_0x88[2];
    int mTab;     // 0x90  the tab ChangeSelectedTab had last. Name ours.
    u32 pad_0x94;
    int mJob;     // 0x98  Wii 0xB4: an index of CSP_JobIconIds, 4 for no icon. Name ours.
    int mIsMale;  // 0x9c  Wii byte 0xB8. Name ours.

    void ChangeSelectedTab(eTabs tab, bool selected); // 0x29A7F0, Wii's name
    void SetupJob(Neighbor *neighbor); // 0x2BA808
};

#endif
