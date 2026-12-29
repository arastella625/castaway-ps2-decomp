#ifndef GAME_UI_TARGETS_S2C_R2LTARGET_H
#define GAME_UI_TARGETS_S2C_R2LTARGET_H

#pragma interface

#include "common/types.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/UIDialog.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/HelpDialog.h"
#include "game/ui/core/HelpDialogCallback.h"

// Wii: R2LRecord, one entry of R2LTarget's list, 0x28 bytes. The destructor frees the array
// with delete[] and the strings at +0x10 and +0xC of each entry, last first. Names ours.
class R2LRecord {
public:
    u32 mTableID;               // 0x00  its row in the RelationshipTable
    class Neighbor *mNeighbor;  // 0x04
    class ERShader *mThumbnail; // 0x08
    BString2 field_0xc;  // 0x0c  first name
    BString2 field_0x10; // 0x10  last name
    int mValue;          // 0x14
    bool mIsMarried;     // 0x18  name ours
    bool mIsMaster;      // 0x1c  "rel_master"
    bool mIsMine;        // 0x20  "rel_mine"
    bool mIsPack;        // 0x24  name ours

    R2LRecord()
        : mTableID(0), mNeighbor(0), mThumbnail(0), mIsMarried(false), mIsMaster(false),
          mIsMine(false), mIsPack(false)
    {
    }
};

// Wii: R2LTarget, a UI target (its strings say "R2L"). PS2 vtable 0x4CE0F0: the destructor
// (0x2B6A40) stores it at +0x84, Draw is UIObjectBase's. A HelpDialogCallback is its second
// base, whose vptr the destructor stores at 0x88 (0x4CE0D8, R2L's own: Wii's slot is
// R2LTarget::onHelpDialogSelection). The fields are Wii's less 0x1C up to the UIDialog, from
// the Wii destructor; PS2 has no WiiMoteToGridInteractor. Names ours.
class R2LTarget : public UIObjectBase, public HelpDialogCallback {
public:
    u32 mFilter;           // 0x8c  Wii 0xA8, the button filter the destructor pops
    R2LRecord *mRecords;   // 0x90  Wii 0xAC, from new[]
    int mTotalInventory;   // 0x94  Wii 0xB0, what Flash reads as "R2L_TotInv"
    int mSelection;        // 0x98  Wii 0xB4
    int mShown[20];        // 0x9c  the record each of the movie's 20 slots shows
    BString2 field_0xec;   // 0xec  Wii 0x108, the selected record's description
    int mValue;            // 0xf0  Wii 0x10C, the selected record's value
    u32 mLevel;            // 0xf4  Wii 0x110, its level, or -1
    int mListOffset;       // 0xf8  cleared by the constructor. Name ours.
    UIDialog mDialog;      // 0xfc  Wii 0x118
    HelpDialog mHelpDialog; // 0x190 Wii 0x1B8

    R2LTarget(); // 0x2B6220
    virtual ~R2LTarget();                                          // 0x2B6A40
    virtual void SetVariable(const char *name, const char *value); // 0x2B6C70
    virtual int GetVariable(const char *name);                     // 0x2C0AF0, a char *
    virtual int GetLocalizable(const char *name);                  // 0x2B6F40
    virtual void Update();                                         // 0x2C0B98, empty

    void SetTabState(bool selected);     // 0x2C0BB0, Wii's name
    void ChangeSelection(int selection); // 0x2B77F0
    void SetupRelationships();           // 0x2B7490, Wii's name
    void SpawnSummaryDialog();           // 0x2C0BA0, empty

    // Wii: R2L_IconHappyFaceShaders, a shader for each level; Wii keeps it outside the class.
    static const u32 sIconHappyFaceShaders[10]; // 0x4CF140
    // The movie's slot names, "R2L_gHead00" and "R2L_gLevel00" on. Names ours.
    static const char *const sHeadNames[20];    // 0x4CF2A8
    static const char *const sLevelNames[20];   // 0x4CF438
    static const char *const sValueNames[20];    // 0x4CF5C8

    virtual void onHelpDialogSelection(int selection); // 0x2C0BA8, empty (Wii's too)
};

// For qsort over the records: people here first, then the family by ID, then by name.
int sort_records_by_name(const void *a, const void *b); // 0x2B72E8

#endif
