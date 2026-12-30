#ifndef GAME_UI_TARGETS_TSC6_MMSTARGET_H
#define GAME_UI_TARGETS_TSC6_MMSTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/tsc5/CHouseSelectMap.h"

// Wii: MMSTarget, a screen that shows the island map. PS2 vtable 0x4D6178: the destructor
// stores it; Set/GetVariable and GetLocalizable are UIObjectBase's.
class MMSTarget : public UIObjectBase {
public:
    CHouseSelectMap *mMap; // 0x88  Wii +0xA4

    MMSTarget();          // 0x2F79D0
    virtual ~MMSTarget(); // 0x2F7EA0
    virtual void Update();
    virtual void Draw(ERC *rc);

    void PauseSlideshow();   // 0x2FBFD0
    void UnpauseSlideshow(); // 0x2FBFE8, called by MMUTarget::OnStartGameComplete
};

#endif
