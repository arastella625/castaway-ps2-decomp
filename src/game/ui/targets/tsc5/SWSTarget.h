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
    // Wii: SWSTarget::SWSRecord, one Sim's entry in the switcher, 0x24 bytes. The destructor is inline on PS2.
    struct SWSRecord {
        cXPerson *mPerson;              // 0x00
        const Interaction *mInteraction; // 0x04
        u32 mInteractionID;             // 0x08  the interaction's GetID, or 0
        BString2 mText;                 // 0x0c
        u32 field_0x10;                 // 0x10
        EResource *mShader;             // 0x14  Wii ERShader *, AddRef'd by the constructor
        const char *mWidget;            // 0x18  the movie's name for its picture. Name ours.
        bool field_0x1c;                // 0x1c  cleared by the constructor
        bool field_0x20;                // 0x20  the constructor's flag: no interaction ID

        SWSRecord(cXPerson *person, const Interaction *interaction, const BString2 &text, u32 icon,
                  ERShader *shader, bool a); // 0x2E79B0
        // The same body for InitSimSwitcher, which inlines it; the last argument only tells the two
        // apart.
        SWSRecord(cXPerson *person, const Interaction *interaction, const BString2 &text, u32 icon,
                  ERShader *shader, bool a, int)
        {
            mPerson = person;
            field_0x20 = a;
            mInteraction = interaction;
            if (interaction && !a)
                mInteractionID = interaction->GetID();
            else
                mInteractionID = 0;
            mText = text;
            field_0x10 = icon;
            mShader = (EResource *)shader;
            field_0x1c = false;
            if (mShader)
                mShader->AddRef();
        }
        ~SWSRecord()
        {
            if (mShader) {
                mShader->DelRef();
                mShader = 0;
            }
        }
    };

    bool mMovieExists; // 0x88  the movie asked for SWS_exists. Name ours, as those below.
    bool mActive;      // 0x8c  Wii a byte: the switcher is up. Name ours.
    bool mWantActive;  // 0x90  Activate sets it, Deactivate clears it. Name ours.
    u32 mButtonFilter; // 0x94  the Apt viewer's button filter id, or 0. Name ours.
    cXPerson *mSelectedPerson; // 0x98  the Sim to switch to. Name ours.
    bool mBusy;        // 0x9c  waiting for the movie's show or hide callback
    int mLoadRow;      // 0xa0  where AddAction puts the next entry
    int mLoadColumn;   // 0xa4
    int mRow;    // 0xa8  Wii +0xBC, the selected Sim's row of mRecords. Name ours.
    int mColumn; // 0xac  Wii +0xC0, the selected entry in that row. Name ours.
    int mCounts[6];      // 0xb0  the entries in each row
    int mNumSims;        // 0xc8  the rows in use
    int mHighlightStart; // 0xcc  the player's row
    SWSRecord *mRecords[6][9]; // 0xd0  Wii +0xE4, six rows of nine. Name ours.
    cXPerson *mLoadPerson; // 0x1a8  the Sim AddAction makes entries for
    bool mLoaded;          // 0x1ac  set by SWS_loaded
    f32 mTimer;            // 0x1b0  Update waits for it to run out
    BString2 mNames[6]; // 0x1b4  Wii +0x1C8; the destructor frees them in a loop. Name ours.

    SWSTarget();                                                   // 0x2D83A8
    virtual ~SWSTarget();                                          // 0x2D8DC8
    virtual void SetVariable(const char *name, const char *value); // 0x2D8F70
    virtual int GetVariable(const char *name);                     // 0x2D9280, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2D94A0, a u16 *
    virtual void Update();                                         // 0x2D9630

    void ActivateSimSwitcher();           // 0x2E7878
    void DeactivateSimSwitcher();         // 0x2E7898
    void PushControllerButtonFilter();    // 0x2E7B30
    void PopControllerButtonFilter();     // 0x2E7BF0
    Interaction *GetInteractionFromID(cXPerson *person, int id) const; // 0x2E7C48
    bool IsSimSwitcherActive();           // 0x2E7988
    cXPerson *GetSimSwitcherPlayer();     // 0x2E78A0
    void AddAction(const Interaction *action, const BString2 &name, u32 icon, ERShader *shader,
                   u32 insertGUID); // 0x2D9890
    // Wii's name: an entry with no interaction, such as "off lot".
    void AddFakeAction(const BString2 &name, u32 icon, ERShader *shader); // 0x2D9A48
    void InitSimSwitcher();               // 0x2D9BE8  Wii's name
    void CleanupSimSwitcherAllocations(); // 0x2E7A70

    static const char *sWidgetNames[6][9]; // 0x499C78  SWS_sn00 to SWS_sn58. Name ours.
};

#endif
