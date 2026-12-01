#include "game/ui/core/CURTarget.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"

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
