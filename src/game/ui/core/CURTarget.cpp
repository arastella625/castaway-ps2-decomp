#include "game/ui/core/CURTarget.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"

// Wii: an entry is pushed with ref 0 and gets the next index (29 when the stack is full); a
// known entry whose flag changes is cleared, and the top drops past cleared entries; one that
// keeps its flag but is not on top is cleared and pushed again.
int CURTarget::DoAddRemoveFromStack(bool visible, int ref, const char *name)
{
    int result = 0;
    if (ref == 0) {
        mStackIndex++;
        if (mStackIndex < 30) {
            mStack[mStackIndex].Set(mStackIndex, visible, name);
            result = mStackIndex;
        } else {
            result = 29;
        }
    } else if (ref > 0) {
        if (visible != mStack[ref].mVisible) {
            mStack[ref].Reset();
            if (ref == mStackIndex) {
                while (mStackIndex > 0 && mStack[mStackIndex].mID == 0)
                    mStackIndex--;
            }
            result = 0;
        } else if (ref != mStackIndex) {
            mStack[ref].Reset();
            result = DoAddRemoveFromStack(visible, 0, name);
        } else {
            result = ref;
        }
    }
    return result;
}

CURTarget::~CURTarget()
{
}

CURTarget *CURTarget::Instance()
{
    if (s_SingletonCURTarget == 0)
        s_SingletonCURTarget = new CURTarget;
    return s_SingletonCURTarget;
}

void CURTarget::Shutdown()
{
    if (s_SingletonCURTarget != 0) {
        delete s_SingletonCURTarget;
        s_SingletonCURTarget = 0;
    }
}

int CURTarget::SetPosition(int x, int y)
{
    if (mX == x && mY == y)
        return ClampCursor();
    mX = x;
    mY = y;
    int moved = ClampCursor();
    UpdateFlashWithPosition(mX, mY);
    return moved;
}

int CURTarget::ClampCursor()
{
    if (!mClampEnabled)
        return 0;
    if (mX == mLastX && mY == mLastY)
        return 0;
    if (mX >= mMinX && mX <= mMaxX && mY >= mMinY && mY <= mMaxY) {
        mLastX = mX;
        mLastY = mY;
        return 0;
    }
    if (mX > mMaxX)
        mX = mMaxX;
    if (mX < mMinX)
        mX = mMinX;
    if (mY > mMaxY)
        mY = mMaxY;
    if (mY < mMinY)
        mY = mMinY;
    mLastX = mX;
    mLastY = mY;
    return 1;
}

// ActionMenu::ShowMenu opens the menu here when the player isn't in direct control.
void CURTarget::GetPosition(int &x, int &y)
{
    x = mX;
    y = mY;
}

void CURTarget::UpdateFlashWithPosition(int x, int y)
{
    char textX[16];
    char textY[16];
    Sprintf(textX, "%d", x);
    Sprintf(textY, "%d", y);
    const char *const args[] = { textX, textY };
    _globals.mAptViewer->NewCallFunction2("cursorSetPos", 0, 0, 2, args);
}

void CURTarget::AddVisibilityRef(int &ref, const char *name)
{
    ref = DoAddRemoveFromStack(true, ref, name);
    SetVisible(mStack[mStackIndex].mVisible);
    SetCursorHighlight(false);
}

void CURTarget::DelVisibilityRef(int &ref, const char *name)
{
    ref = DoAddRemoveFromStack(false, ref, name);
    SetVisible(mStack[mStackIndex].mVisible);
    SetCursorHighlight(false);
}

// Wii also tells the controller manager; PS2 only tells Flash.
void CURTarget::SetVisible(bool visible)
{
    if (mVisible == visible)
        return;
    mVisible = visible;
    char text[16];
    if (visible)
        Sprintf(text, "%s", "1");
    else
        Sprintf(text, "%s", "0");
    const char *const args[] = { text };
    _globals.mAptViewer->NewCallFunction2("cursorVisible", 0, 0, 1, args);
}

// Flash's cursor frame: "0"/"1" in state 0 by the highlight, fixed frames for states 1, 11
// and 12, otherwise two frames per state, the second highlighted. Wii also sends the alpha.
void CURTarget::UpdateFlashCursor()
{
    char text[16];
    switch (mCursorState) {
    case 0:
        Sprintf(text, "%s", mHighlight ? "1" : "0");
        break;
    case 1:
        Sprintf(text, "%s", "2");
        break;
    case 11:
        Sprintf(text, "%s", "21");
        break;
    case 12:
        Sprintf(text, "%s", "22");
        break;
    default:
        Sprintf(text, "%d", mHighlight ? mCursorState * 2 : mCursorState * 2 - 1);
        break;
    }
    const char *const args[] = { text };
    _globals.mAptViewer->NewCallFunction2("cursorHilite", 0, 0, 1, args);
}

u32 CURTarget::GetCursorHighlight()
{
    return mHighlight;
}

void CURTarget::SetCursorState(int state)
{
    if (mCursorState == state)
        return;
    mCursorState = state;
    UpdateFlashCursor();
}

void CURTarget::SetCursorHighlight(bool highlight)
{
    if (mHighlight == highlight)
        return;
    mHighlight = highlight;
    UpdateFlashCursor();
}

CURTarget::CURTarget()
    : mVisible(false), mX(0), mY(0), mLastX(0), mLastY(0), mMinX(0), mMaxX(0x280), mMinY(0), mMaxY(0x1C0),
      mCursorState(0), mClampEnabled(false), mStackIndex(0)
{
    UI_OBJECT_FUNCTORS(CURTarget);
    mBankName = "CURTarget";
    UIObjectBaseInit();
}
