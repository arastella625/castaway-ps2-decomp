#ifndef GAME_UI_TARGETS_TSC5_SWSTARGET_H
#define GAME_UI_TARGETS_TSC5_SWSTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/level/EResource.h"

class cXPerson;

// Wii: SWSTarget, the Sim switcher (screen 0x4C). PS2 vtable 0x4D33C8, which its destructor
// stores. Only the fields the destructor touches.
class SWSTarget : public UIObjectBase {
public:
    // Wii: SWSTarget::SWSRecord, one Sim's entry in the switcher, 0x20 bytes (from its Wii
    // constructor). The destructor is inline on PS2.
    struct SWSRecord {
        cXPerson *mPerson;              // 0x00
        const Interaction *mInteraction; // 0x04
        u32 mInteractionID;             // 0x08  the interaction's GetID, or 0
        BString2 mText;                 // 0x0c
        u32 field_0x10;                 // 0x10
        EResource *mShader;             // 0x14  Wii ERShader *, AddRef'd by the constructor
        u32 field_0x18;                 // 0x18
        u8 field_0x1c;                  // 0x1c
        u8 field_0x1d;                  // 0x1d

        ~SWSRecord()
        {
            if (mShader) {
                mShader->DelRef();
                mShader = 0;
            }
        }
    };

    u32 pad_0x88[3];
    u32 mButtonFilter; // 0x94  the Apt viewer's button filter id, or 0. Name ours.
    u32 pad_0x98[4];
    int mRow;    // 0xa8  Wii +0xBC, the selected Sim's row of mRecords. Name ours.
    int mColumn; // 0xac  Wii +0xC0, the selected entry in that row. Name ours.
    u32 pad_0xb0[8];
    SWSRecord *mRecords[6][9]; // 0xd0  Wii +0xE4, six rows of nine. Name ours.
    u32 pad_0x1a8[3];
    BString2 mNames[6]; // 0x1b4  Wii +0x1C8; the destructor frees them in a loop. Name ours.

    virtual ~SWSTarget();                                          // 0x2D8DC8
    virtual void SetVariable(const char *name, const char *value); // 0x2D8F70
    virtual int GetVariable(const char *name);                     // 0x2D9280, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2D94A0, a u16 *
    virtual void Update();                                         // 0x2D9630

    void ActivateSimSwitcher();           // 0x2E7878
    void DeactivateSimSwitcher();         // 0x2E7898
    void PopControllerButtonFilter();     // 0x2E7BF0
    void CleanupSimSwitcherAllocations(); // 0x2E7A70
};

#endif
