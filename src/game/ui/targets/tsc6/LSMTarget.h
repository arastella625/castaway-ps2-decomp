#ifndef GAME_UI_TARGETS_TSC6_LSMTARGET_H
#define GAME_UI_TARGETS_TSC6_LSMTARGET_H

#pragma interface

#include "common/types.h"
#include "common/EVec2.h"
#include "game/interactor/CursorMovementTracker.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIReflow.h"
#include "game/ui/targets/tsc5/UIStringGenerator.h"

class BString2;

// Wii: LSMTarget::LotRecord, one lot's state; the Wii has four bytes then two words. The PS2
// reads the first as a word. Names ours.
struct LotRecord {
    bool mVisible; // 0x0  DoesIslandHaveVisibleLot tests it
    bool mBlocked; // 0x4  the Sim can't travel there from here. Names ours: UpdateAllLotShaders
    bool mKnown;   // 0x8  picks the shader by this and the next
    bool mCurrent; // 0xc  Wii +0x3: where the Sim is
    int mKind;    // 0x10  Wii +0x4: no icon for 0, its own icon for 2 (UpdateAllLotVisibility)
    int mState;   // 0x14  Wii +0x8: GetLotAtCursor skips a lot in state 6

    LotRecord() : mVisible(false), mBlocked(false), mKnown(false), mCurrent(false), mKind(0), mState(0) {}
};

// Wii: an entry of LSMTarget::m_LotRectTable, a lot's rectangle on the map. Names ours.
struct LotRect {
    int mLeft, mTop, mRight, mBottom;
};

// Wii: LSMTarget, the lot selection map. PS2 vtable 0x4D6238: the destructor (0x2F39A0)
// stores it; Draw is UIObjectBase's. The fields are Wii's less 0x1C; the destructor's string
// still says NGHTarget. Names ours.
class LSMTarget : public UIObjectBase {
public:
    u32 mFilter;            // 0x88  Wii 0xA4, the Apt viewer's button filter id
    LotRecord *mLotData[27]; // 0x8c  Wii 0xA8, freed with plain deletes
    UIReflow mReflow;       // 0xf8  Wii 0x114
    UIStringGenerator field_0x110; // 0x110  Wii 0x12C, the lots' names in the movie
    UIStringGenerator field_0x118; // 0x118  Wii 0x134, and their icons'
    int mLot;       // 0x120 Wii +0x13C, the lot under the cursor. Name ours.
    int mNextLot;   // 0x124 Wii +0x140, GetLotAtCursor's answer this frame. Name ours.
    int mCurrentLot; // 0x128 Wii +0x144, the lot the Sim leaves from. Name ours.
    int mMapX;      // 0x12c Wii +0x148, the map's offset on screen, taken off the cursor
    int mMapY;      // 0x130 Wii +0x14C
    int mNeighborID; // 0x134 Wii +0x150, the Sim who travels. Name ours.
    int mFrames;    // 0x138 Wii +0x154, frames since the start; Update waits for 8. Name ours.
    int mLegend;    // 0x13c Wii +0x158, the legend is open. Name ours.
    int mIsland;    // 0x140 Wii +0x15C, the island on screen. Name ours.
    int mNextIsland; // 0x144 the island to scroll to. The names from here to 0x164 are ours.
    int mScrolling; // 0x148 the map is moving, until LSM_tween_callback
    int mInfoTween; // 0x14c the info box is changing width, and its background
    int mInfoBackgroundTween; // 0x150
    int mShownLot;  // 0x154 Wii +0x168: SetupIslandText copies mLot here. Name ours.
    int mInfoLot;   // 0x158 the lot the info box is up to date with
    int mInfoOpen;  // 0x15c
    int mInfoWidth; // 0x160 the text's width in the box; 0 before the first
    int mInfoFrames; // 0x164 frames with no lot under the cursor; the box closes after 6
    InteractorModule::CursorMovementTracker mTracker; // 0x168 Wii +0x17C
    EVec2 mCursor;  // 0x19c Wii +0x1CC, the cursor on screen
    int mLotSeen;   // 0x1a4 set once Update has taken a lot from the cursor. Name ours.
    EVec2 mStick;   // 0x1a8 the stick, 0 within the dead zone. Name ours.
    f32 mDeadZone;  // 0x1b0 name ours
    int mLastTiki;  // 0x1b4 the tiki shader shown last; Update never writes it. Name ours.

    LSMTarget(); // 0x2F2E68
    virtual ~LSMTarget();                                          // 0x2F39A0
    virtual void SetVariable(const char *name, const char *value);
    virtual int GetVariable(const char *name);     // 0x2FAA18, a char *
    virtual int GetLocalizable(const char *name);  // 0x2F40A8, a u16 *
    virtual void Update();
    void MakeTravelTimeMsg(BString2 &text);  // 0x2F5210
    int IsValidLot(int lot);                 // 0x2FADF0
    inline int IsValidLotInline(int lot);    // MakeTravelTimeMsg's copy
    // Islands 0, 1 and 2 hold lots 0-5, 6-15 and 16-26.
    int DoesIslandHaveVisibleLot(int island); // 0x2FADF8
    int GetIslandFromLot(int lot);           // 0x2FAEA0
    void GetLotCenterPoint(int lot, int &x, int &y); // 0x2FAEC8

    static LotRect m_LotRectTable[27];       // 0x49A520
    static u32 m_plumbbobShaderTable[4];     // 0x49A4C0
    static u32 m_litTikiShaderTable[4];      // 0x49A4D0
    static int m_islandCenterPointTable[3][2]; // 0x49A4E0, the map's offset for each island
    static int m_scrollTimeTable[3][3];      // 0x49A4F8, from one island to another
    bool ReadStick();                    // 0x2FABF0, PS2's own. Name ours.
    void UpdateAllLotShaders();          // 0x2F4C60, Wii's name
    void UpdateAllLotVisibility();       // 0x2F4AF0, Wii's name
    void SetupIslandText();              // 0x2F4E88, Wii's name
    inline int DoesIslandHaveVisibleLotInline(int island);
    void ResetCursor();                  // 0x2FAAB8
    void SetCursor(u32 x, u32 y);        // 0x2FAB18
    int GetLotAtCursor(EVec2 &cursor);   // 0x2FACE8
    const u16 *GetLotName(int lot);
    EVec2 GetTextSize(u16 *text, EVec2 origin, EVec2 bounds, f32 fontSize); // 0x2F50C8
};

#endif
