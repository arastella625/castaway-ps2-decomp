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
    bool mHere;    // 0x4  names ours: the two UpdateAllLotShaders picks the shader by
    bool mKnown;   // 0x8
    bool field_0xc; // 0xc  Wii +0x3: set for the lot the trip starts from
    int mKind;    // 0x10  Wii +0x4: no icon for 0, its own icon for 2 (UpdateAllLotVisibility)
    int mState;   // 0x14  Wii +0x8: GetLotAtCursor skips a lot in state 6

    LotRecord() : mVisible(0), mHere(0), mKnown(0), field_0xc(0), mKind(0), mState(0) {}
};

// Wii: an entry of LSMTarget::m_LotRectTable, a lot's rectangle on the map. Names ours.
struct LotRect {
    int mLeft, mTop, mRight, mBottom;
};

// An entry of LSMTarget::m_islandCenterPointTable. Name ours.
struct MapOffset {
    int mX, mY;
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
    int mCurrentLot; // 0x124 Wii +0x140, INV_LotNumber less one. Name ours.
    int mFromLot;   // 0x128 Wii +0x144, where the trip starts (MakeTravelTimeMsg). Name ours.
    int mMapX;      // 0x12c Wii +0x148, the map's offset on screen, taken off the cursor
    int mMapY;      // 0x130 Wii +0x14C
    int mSim;       // 0x134 Wii +0x150, whose energy the trip takes. Name ours.
    int mTicks;       // 0x138 Wii +0x154: Update counts it. Name ours.
    int mLegend;      // 0x13c Wii +0x158: 1 while the legend shows. Name ours.
    int mIsland;    // 0x140 Wii +0x15C, the island on screen. Name ours.
    int mNextIsland;  // 0x144 Wii +0x160, the island to scroll to. Name ours.
    // Wii bytes at 0x164 to 0x166, set until the movie calls back: the map scrolls, and the
    // info gadget and its background change size. Names ours.
    bool mScrolling;       // 0x148
    bool mGadgetTween;     // 0x14c
    bool mGadgetBkgTween;  // 0x150
    int mShownLot;  // 0x154 Wii +0x168: SetupIslandText copies mLot here. Name ours.
    // Wii +0x16C to +0x178, the info gadget with the lot's name and travel time. Names ours.
    int mGadgetLot;   // 0x158 the lot it shows
    bool mGadgetOpen; // 0x15c
    int mGadgetWidth; // 0x160
    int mGadgetIdle;  // 0x164 updates with no lot under the cursor; it closes after 6
    InteractorModule::CursorMovementTracker mTracker; // 0x168 Wii +0x17C
    EVec2 mCursor;  // 0x19c Wii +0x1CC, the cursor on screen
    bool mLotChecked; // 0x1a4 Wii +0x1D4, a byte: set by the first look at the cursor. Name ours.
    EVec2 mStick;     // 0x1a8
    f32 mDeadZone;    // 0x1b0 0.1 from the constructor; a smaller stick value reads as 0
    int field_0x1b4;  // 0x1b4 Update's random frame is moved on when it is this one; never set
    // NeighborhoodState::Update allocates 0x1B8 bytes

    LSMTarget(); // 0x2F2E68
    virtual ~LSMTarget();                                          // 0x2F39A0
    virtual void SetVariable(const char *name, const char *value);
    virtual int GetVariable(const char *name);     // 0x2FAA18, a char *
    virtual int GetLocalizable(const char *name);  // 0x2F40A8, a u16 *
    virtual void Update();
    void MakeTravelTimeMsg(BString2 &text);  // 0x2F5210
    int IsValidLot(int lot);                 // 0x2FADF0
    // Islands 0, 1 and 2 hold lots 0-5, 6-15 and 16-26.
    int DoesIslandHaveVisibleLot(int island); // 0x2FADF8
    int GetIslandFromLot(int lot);           // 0x2FAEA0
    void GetLotCenterPoint(int lot, int &x, int &y); // 0x2FAEC8

    static LotRect m_LotRectTable[27];       // 0x49A520
    // Wii's name; the map's offset for each island.
    static MapOffset m_islandCenterPointTable[3]; // 0x49A4E0
    static u32 m_plumbbobShaderTable[4];          // 0x49A4C0, Wii's name
    static u32 m_litTikiShaderTable[4];           // 0x49A4D0, Wii's name
    static int m_scrollTimeTable[3][3];           // 0x49A4F8, Wii's name: from, to
    bool ReadStick();                    // 0x2FABF0, name ours: mStick, or false with no controller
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
