#ifndef GAME_UI_CORE_CURTARGET_H
#define GAME_UI_CORE_CURTARGET_H

#pragma interface

#include "common/types.h"
#include "game/statemachine/UIObjectBase.h"

// Wii: CursorStackItem, one entry of the cursor's visibility stack: Set(int, bool, const char *).
// 12 bytes; CURTarget::AddVisibilityRef reads the flag of the current one. Names ours.
struct CursorStackItem {
    int mID;           // 0x00
    bool mVisible;     // 0x04  bool is 4 bytes in this compiler, 1 on Wii
    const char *mName; // 0x08

    // The order of these three bodies is the evidence: an in-class body is compiled before
    // the bodies below it, so the constructor calls Reset out of line (0x27F270, from
    // CURTarget's constructor) and Reset calls Set out of line (0x27F298), while
    // CURTarget::DoAddRemoveFromStack inlines both and Reset's call to Set stays a call.
#ifdef UI_DEFINES_INLINE_COPIES // UIInlineCopies.cpp has the out-of-line copies
    CursorStackItem();
    void Reset();                                       // 0x27F270
    void Set(int id, bool visible, const char *name);   // 0x27F298
#else
    CursorStackItem() { Reset(); }
    void Reset() { Set(0, false, 0); }
    void Set(int id, bool visible, const char *name)
    {
        mID = id;
        mVisible = visible;
        mName = name;
    }
#endif
};

// Wii: CURTarget, the on-screen cursor, a singleton UI target. PS2 vtable 0x4C5318: the
// constructor (0x278BF0) stores it, and the slots are UIObjectBase's with only the destructor
// overridden. 0x224 bytes (Instance allocates it). The fields from +0x88 are Wii's from +0xA4
// less 0x1C, except that PS2 has no cursor alpha (Wii +0xC8); its bools are 4 bytes, Wii 1.
class CURTarget : public UIObjectBase {
public:
    bool mVisible;     // 0x88  Wii 0xA4
    // The cursor, in the Flash stage's 640 x 448 units: the constructor sets the bounds at
    // +0x9C to +0xA8 to x 0 to 0x280 and y 0 to 0x1C0, and ClampCursor keeps it inside them.
    int mX;            // 0x8c
    int mY;            // 0x90
    int mLastX;        // 0x94  the last position ClampCursor accepted. Name ours.
    int mLastY;        // 0x98
    int mMinX;         // 0x9c
    int mMaxX;         // 0xa0
    int mMinY;         // 0xa4
    int mMaxY;         // 0xa8
    int mCursorState;  // 0xac  Wii 0xCC
    bool mHighlight;   // 0xb0  Wii 0xD0
    bool mClampEnabled; // 0xb4  Wii 0xD1; ClampCursor does nothing while it is 0. Name ours.
    int mStackIndex;   // 0xb8  Wii 0xD4, the current entry of mStack. Name ours.
    CursorStackItem mStack[30]; // 0xbc

    CURTarget(); // 0x278BF0
    virtual ~CURTarget(); // 0x2800C0

    static CURTarget *s_SingletonCURTarget; // 0x492F3C

    static CURTarget *Instance(); // 0x2800F0
    static void Shutdown();       // 0x280138
    int SetPosition(int x, int y); // 0x280180, ClampCursor's result
    int ClampCursor();             // 0x2801F0, 1 when it moved the cursor
    void GetPosition(int &x, int &y);
    void UpdateFlashWithPosition(int x, int y); // 0x280308
    // A visibility reference: ref is 0 for a new entry and comes back as the entry's index.
    void AddVisibilityRef(int &ref, const char *name); // 0x2803B0
    void DelVisibilityRef(int &ref, const char *name); // 0x280418
    int DoAddRemoveFromStack(bool visible, int ref, const char *name); // 0x2790C8
    void SetVisible(bool visible);  // 0x280480
    u32 GetCursorHighlight();
    void SetCursorState(int state); // 0x280510  Wii's parameter is the enum CursorState
    void SetCursorHighlight(bool highlight); // 0x280538
    void UpdateFlashCursor();       // 0x279220
};

#endif
