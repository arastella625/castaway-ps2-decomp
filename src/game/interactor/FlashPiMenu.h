#ifndef GAME_INTERACTOR_FLASHPIMENU_H
#define GAME_INTERACTOR_FLASHPIMENU_H

#include "base/core/EContainerStream.h"

class IBaseSimInstance;

// Wii: FlashPiMenu, the pie menu. Only what DirectInteractor uses is declared; ActionMenu.cpp
// has its own view.
class FlashPiMenu {
public:
    // What direct control keeps in the menu, cleared by InitDirectControlData. Names ours.
    struct DirectControlData {
        int field_0x0; // 0x0
        int field_0x4; // 0x4
        int field_0x8; // 0x8
        int field_0xc; // 0xc

        void Init()
        {
            field_0x0 = 0;
            field_0x4 = 0;
            field_0x8 = 0;
            field_0xc = 0;
        }
    };

    u32 pad_0x0[2];
    DirectControlData mDirectControl; // 0x08

    void InitDirectControlData() { mDirectControl.Init(); }
    bool CreateObjectMenuFromObjList(TNodeList<IBaseSimInstance *> &objects); // 0x324CB8
};

#endif
