#ifndef GAME_UI_TARGETS_S2C_PRGTARGET_H
#define GAME_UI_TARGETS_S2C_PRGTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: PRGTarget, a UI target (its strings say "PRG"). PS2 vtable 0x4CE130: the destructor
// (0x2B5CB0) stores it at +0x84; Update and Draw are UIObjectBase's. Names ours.
class PRGTarget : public UIObjectBase {
public:
    bool mLoaded;  // 0x88  Wii 0xA4, a byte: the destructor unloads the screen only when set
    u32 mFilter;   // 0x8c  Wii 0xA8, a button filter id
    int field_0x90; // 0x90  Wii 0xAC: 2 for a pet when Flash asks "PRG_Sections", else 0
    int field_0x94; // 0x94  Wii 0xB0: 1 for a pet, else 0

    PRGTarget(bool loadScreen); // 0x2B53C0
    virtual ~PRGTarget();                                          // 0x2B5CB0
    virtual void SetVariable(const char *name, const char *value); // 0x2C0678
    virtual int GetVariable(const char *name);                     // 0x2C0710
    virtual int GetLocalizable(const char *name);                  // 0x2B5E18

    // One line of the statistics page: the value, what it is out of (0 for an amount of money)
    // and the name's string. The table's name is Wii's.
    struct StatusFetcher {
        int (*mGetValue)();
        int (*mGetMaximum)();
        const char *mName;
    };
    static const StatusFetcher m_StatusFetchers[4]; // 0x499880

    void OnCancelKeyPressed(const char *name, const char *value); // 0x2C07F0
    void SetTabState(bool selected);                              // 0x2C0800, Wii's name
    void Shutdown();                                              // 0x2C0888
};

// The statistics page's values and what each is out of, Wii's names. CareerStats.h has the careers'.
int GetIndividualTotalSkillPoints();         // 0x2B5270
int GetIndividualTotalSkillPointsPossible(); // 0x2C0410, 70
int GetIndividualMaxedSkills();              // 0x2B5320
int GetIndividualMaxedSkillsPossible();      // 0x2C0418, 7

// Wii: PRG_CLOSE_MENU, a variable name kept in a pointer (the other names are literals).
extern const char *PRG_CLOSE_MENU; // 0x49987C

#endif
