#include "engine/utility/EController.h"

// Wii: forgets the frame's input. With keepHeld clear, the held masks become ~0 so that
// buttons still down are not taken as new presses.
void EControllerData::Clear(bool keepHeld)
{
    int i;

    mLastDown = 0;
    mLastPressed = 0;
    mLastReleased = 0;
    mConsumed = 0;
    for (i = 0; i < 2; i++) {
        mStick[i][0] = mStick[i][1] = mLastStick[i][0] = mLastStick[i][1] = 0.0f;
        mStickMove[i][0] = mStickMove[i][1] = mLastStickMove[i][0] = mLastStickMove[i][1] = 0.0f;
        mStickCrossed[i][0] = mStickCrossed[i][1] = 0;
    }
    if (!keepHeld) {
        mUp = mLastUp = 0xFFFFFFFF;
    } else {
        mUp = mLastUp = 0;
    }
    mButtons = 0;
    mLastButtons = 0;
    mDown = 0;
    mPressed = 0;
    mReleased = 0;
    for (i = 0; i < 32; i++) {
        mChanged &= ~(1 << i);
        mToggled &= ~(1 << i);
    }
}

// Wii: starts a frame, keeping the last one's masks and sticks.
void EControllerData::Reset(bool keepHeld)
{
    int i;

    mLastDown = mDown;
    mLastUp = mUp;
    mLastPressed = mPressed;
    mLastReleased = mReleased;
    mPressed = 0;
    mReleased = 0;
    mDown = 0;
    mConsumed = 0;
    for (int s = 0; s < 2; s++) {
        for (int j = 0; j < 2; j++) {
            mLastStick[s][j] = mStick[s][j];
            mLastStickMove[s][j] = mStickMove[s][j];
            mStickMove[s][j] = 0.0f;
            mStickCrossed[s][j] = 0;
        }
    }
    if (!keepHeld) {
        mUp = 0xFFFFFFFF;
    } else {
        mUp = 0;
    }
    for (i = 0; i < 32; i++) {
        mChanged &= ~(1 << i);
        mToggled &= ~(1 << i);
    }
}

#ifdef NON_MATCHING
// 33 of 81 words (the game's is 77). The sticks and masks match; the last loop doesn't. The
// game tests each bit with movz on a 1 it copies from a register, and works out both inverted
// masks and the loop test before the first branch. Tried: TestBit returning bool, int, long
// and u8 from if/else, early returns, a ternary and != 0 (29 words at best, with the test
// folded away), and SetBit with and without its mask in a local.
// Wii's. mConsumed stays with the destination.
EControllerData &EControllerData::operator=(const EControllerData &other)
{
    int i;

    mButtons = other.mButtons;
    mLastButtons = other.mLastButtons;
    mDown = other.mDown;
    mLastDown = other.mLastDown;
    mUp = other.mUp;
    mLastUp = other.mLastUp;
    mPressed = other.mPressed;
    mReleased = other.mReleased;
    mLastPressed = other.mLastPressed;
    mLastReleased = other.mLastReleased;
    for (i = 0; i < 2; i++) {
        mStick[i][0] = other.mStick[i][0];
        mStick[i][1] = other.mStick[i][1];
        mLastStick[i][0] = other.mLastStick[i][0];
        mLastStick[i][1] = other.mLastStick[i][1];
        mStickMove[i][0] = other.mStickMove[i][0];
        mStickMove[i][1] = other.mStickMove[i][1];
        mLastStickMove[i][0] = other.mLastStickMove[i][0];
        mLastStickMove[i][1] = other.mLastStickMove[i][1];
        mStickCrossed[i][0] = other.mStickCrossed[i][0];
        mStickCrossed[i][1] = other.mStickCrossed[i][1];
    }
    for (i = 0; i < 32; i++) {
        SetBit(mChanged, i, TestBit(other.mChanged, i));
        SetBit(mToggled, i, TestBit(other.mToggled, i));
    }
    return *this;
}
#endif
