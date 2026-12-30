#ifndef GAME_UI_TARGETS_S2C_CSPTARGET_H
#define GAME_UI_TARGETS_S2C_CSPTARGET_H

#pragma interface

#include "game/simulator/utility/BString2.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialog.h"
#include "game/ui/core/HelpDialogCallback.h"
#include "game/ui/core/UIReflow.h"

class Neighbor;

// Wii: CSPTarget, the character sheet: the Sim's skills, job and personality. PS2 vtables
// 0x4CE388 and, for the HelpDialogCallback, 0x4CE370. The fields are Wii's less 0x1C. Names ours.
class CSPTarget : public UIObjectBase, public HelpDialogCallback {
public:
    // Wii: CSPTarget::eTabs. Names of the values ours.
    enum eTabs { kTab0, kTab1, kTab2 };

    bool mLoaded;       // 0x8c  set when Flash asks for "CSP_exists"; the destructor unloads on it
    eTabs mTab;         // 0x90  the tab ChangeSelectedTab had last
    u32 mFilter;        // 0x94  the button filter the destructor pops
    int mJob;           // 0x98  Wii 0xB4: an index of CSP_JobIconIds, 4 for no icon
    int mIsMale;        // 0x9c  Wii byte 0xB8
    int mSkills[7];     // 0xa0  0 to 10, in the order of "CSP_SkillName%i"
    int mTraits[5];     // 0xbc  0 to 10, "CSP_TraitVal%i"
    int mZodiac;        // 0xd0
    BString2 mZodiacName;   // 0xd4
    HelpDialog mHelpDialog; // 0xd8
    UIReflow mReflow;       // 0x178

    // load is false when another screen (PERTarget) shows the sheet as part of itself.
    CSPTarget(eTabs tab, bool load);                               // 0x2992D8
    virtual ~CSPTarget();                                          // 0x299E50
    virtual void SetVariable(const char *name, const char *value); // 0x2BA750
    virtual int GetVariable(const char *name);                     // 0x299FE8, a char *
    virtual int GetLocalizable(const char *name);                  // 0x29A2A8, a u16 *

    void ChangeSelectedTab(eTabs tab, bool selected); // 0x29A7F0, Wii's name
    void SetupSkills(const Neighbor *neighbor);       // 0x29A9D0, Wii's name
    void SetupPersonality(Neighbor *neighbor);        // 0x29AA68, Wii's name
    void SetupJob(Neighbor *neighbor);                // 0x2BA808

    virtual void onHelpDialogSelection(int selection); // 0x2BA8F0, empty
};

#endif
