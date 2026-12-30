#ifndef GAME_UI_TARGETS_TSC5_KNLTARGET_H
#define GAME_UI_TARGETS_TSC5_KNLTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"
#include "game/ui/targets/tsc5/NumericalInputSpinner.h"

// Wii: KNLTarget, the pet kennel screen. PS2 vtable 0x4D3520: the destructor stores it; Draw is
// UIObjectBase's. The fields are only the ones the functions decompiled so far touch.
class KNLTarget : public UIObjectBase {
public:
    enum KNLArrowState { };

    UIReflow mReflow; // 0x88  Wii +0xA4
    // As in PPCTarget: Wii bytes at +0xBC to +0xBF. Names ours.
    bool field_0xa0;  // 0xa0
    bool field_0xa4;  // 0xa4
    bool field_0xa8;  // 0xa8
    bool field_0xac;  // 0xac
    u32 pad_0xb0[2];
    u32 mFilter;      // 0xb8  Wii +0xC8, the button filter the open menu pushes. Name ours.
    int mDays;        // 0xbc  Wii +0xCC; the name is ours
    int field_0xc0;   // 0xc0  Wii +0xD0
    UISimulatorSupport::NumericalInputSpinner mSpinner; // 0xc4  Wii +0xD4

    // Wii: m_sCostPerKennelDay, pet points per day.
    static int m_sCostPerKennelDay; // 0x499C68
    static int m_sMaximumKennelDays;    // 0x499C64, Wii's name: CapDitchAmount's limit

    int PetPointsToSpend();
    KNLTarget();          // 0x2D2360
    static int GetCostPerDay(); // 0x2E69F8  Wii's name
    virtual ~KNLTarget(); // 0x2D2B58
    virtual void SetVariable(const char *name, const char *value); // 0x2D2CD0
    virtual int GetVariable(const char *name); // a char *
    virtual int GetLocalizable(const char *name); // 0x2E6388
    virtual void Update();
    void ShowKNLMenu(); // 0x2E67B8
    void ShowKNLMenu_Begin();
    void HideKNLMenu_Begin();
    void RefreshLocalizables(); // 0x2E66E8
    void CapDitchAmount();      // 0x2D3028
    bool OnDpadLeft();          // 0x2E65A8
    bool OnDpadRight();         // 0x2E6650
    void UpdateSwfArrowState(KNLArrowState left, KNLArrowState right, bool submit); // 0x2E6888
    // Wii's names, from SetVariable's Wii body.
    bool OnDpadUp();            // 0x2E6528
    bool OnDpadDown();          // 0x2E6568
    bool OnSelect();            // 0x2D3190
    void HideKNLMenu();         // 0x2E67C8
    void UpdateSelectionState(int selection); // 0x2D33A8

    // Wii: m_sUserEnteredDays; the tree waiting on the screen returns true when it is above 0.
    static int m_sUserEnteredDays; // 0x499C6C
};

#endif
