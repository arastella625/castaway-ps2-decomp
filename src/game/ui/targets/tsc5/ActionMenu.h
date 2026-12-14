#ifndef GAME_UI_TARGETS_TSC5_ACTIONMENU_H
#define GAME_UI_TARGETS_TSC5_ACTIONMENU_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: ActionMenu, the interaction menu (the Flash movie tsc5_interaction_menu). See
// docs/formats/ui.md. PS2 vtable 0x4D3DD8, which its destructor stores; H2DTarget's
// destructor deletes it through slot 1. Wii offsets are 0x1C more up to the menu item.
class ActionMenu : public UIObjectBase {
public:
    // Wii: ActionMenu::MenuItem, a menu entry: an Interaction and a BString2 on Wii (0x60
    // bytes there). The PS2 size is not proven; ours runs up to the filter.
    struct MenuItem {
        u8 pad_0x0[0xcc];
        ~MenuItem(); // 0x2E0000
    };

    u32 pad_0x88[2];
    MenuItem mRoot;            // 0x90   Wii +0xAC
    u32 mControllerFilter;     // 0x15c  the EController filter PopControllerButtonFilter removes
    u32 pad_0x160[5];
    void *mAptStrings[12];     // 0x174  Wii +0x184, freed with SimsAptFreeFunc. Name ours.
    u32 pad_0x1a4[9];
    BString2 field_0x1c8;      // 0x1c8  Wii +0x1C4
    int mHarvestCount;         // 0x1cc  the movie's IMU_count, shown by imuShowCount

    virtual ~ActionMenu();                                         // 0x2C1B50
    virtual void SetVariable(const char *name, const char *value); // 0x2C2B00
    virtual int GetVariable(const char *name);                     // 0x2C29C8, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2C2D40, a u16 *
    virtual void Update();                                         // 0x2C2370

    void SetupHarvestCount(int count);
    void CloseMenu(bool a); // 0x2DFCA0; SequenceManager::StartSequence passes false
    void SetBackdrop(bool on);         // 0x2E04C8
    void PopControllerButtonFilter();  // 0x2E0478
};

#endif
