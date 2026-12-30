#ifndef GAME_UI_TARGETS_TSC5_RSPTARGET_H
#define GAME_UI_TARGETS_TSC5_RSPTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/statemachine/UIObjectBase.h"

// One entry of RSPTarget's list, 0x20 bytes, ending in two strings. Names ours.
struct RSPEntry {
    u32 mGUID;           // 0x0
    class Neighbor *mNeighbor; // 0x4
    class ERShader *mThumbnail; // 0x8  as in R2LRecord; never set
    int field_0xc;       // 0xc  printed as RSP_rel<n>
    bool mIsMarried;     // 0x10  name ours
    int mDistance;       // 0x14 sort_records_by_distance's key
    BString2 field_0x18; // 0x18
    BString2 field_0x1c; // 0x1c

    RSPEntry() : mGUID(0), mNeighbor(0), mThumbnail(0), field_0xc(0), mIsMarried(false), mDistance(0) {}
};

// Wii: RSPTarget, the relationship side panel. PS2 vtable 0x4D34A0: the destructor (0x2D5130)
// stores it; SetVariable and Draw are UIObjectBase's. The fields are only the ones the
// functions decompiled so far touch. Wii offsets are 0x1C more (+0x10 more from +0xB8 on).
class RSPTarget : public UIObjectBase {
public:
    int mExists;  // 0x88  Wii +0xA4, a byte; set when the movie asks RSP_exists. Name ours.
    int mActive;  // 0x8c  Wii +0xA5, a byte: IsRelationshipSidePanelActive returns it
    int mShown;   // 0x90  Wii +0xA6, a byte: Show sets it, Hide clears it. Name ours.
    int mTextButtonPressed; // 0x94  Wii +0xA7, a byte: SetTextButtonPressed clears it
    int mTextShown; // 0x98  Wii +0xA8, a byte: the text half's state as last sent to the movie
    RSPEntry *mEntries; // 0x9c  an array from new[]; the destructor frees it
    int mTotalEntries;  // 0xa0  mEntries' length; the panel shows mNumEntries of them
    int mNumEntries;    // 0xa4  Wii +0xB4
    int mDirty;         // 0xa8  Wii +0xB8, a byte: RelationshipChangeOccured sets it. Name ours.
    float mRefreshTimer; // 0xac  Wii +0xBC, counts down to the next refresh. Name ours.
    float mRefreshStep;  // 0xb0  Wii +0xC0. Name ours.
    class cXPerson *mPlayer; // 0xb4  Wii +0xC4, _globals.mPlayerPerson when last refreshed
    int mHilite;  // 0xb8  Wii +0xC8, the highlighted entry. Name ours.

    RSPTarget();          // 0x2D4A50
    virtual ~RSPTarget(); // 0x2D5130
    virtual int GetVariable(const char *name);    // 0x2E6EE0, a char *
    virtual int GetLocalizable(const char *name); // 0x2D52F0, a u16 *
    virtual void Update();                        // 0x2D54B8

    void UpdateRelationshipSidePanel();    // 0x2D5618
    void RefreshRelationships();           // 0x2D58E0
    int IsRelationshipSidePanelActive();   // 0x2E6FB8
    void SetTextButtonPressed(bool pressed); // 0x2E6FC0
    void ShowRelationshipSidePanel();      // 0x2E6F90
    int HideRelationshipSidePanel();       // 0x2E6FA8, whether it was shown
    void RelationshipChangeOccured();      // 0x2E6FE8  sic, Wii's spelling
};

// For qsort over the entries: people here first by distance, then the family by ID, then by name.
int sort_records_by_distance(const void *a, const void *b); // 0x2D5740
int sort_records_by_relationship(const void *a, const void *b); // 0x2E6FC8

#endif
