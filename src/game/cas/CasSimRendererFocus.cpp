#include "game/cas/CasSimRenderer.h"
#include "game/cas/SimModelTSC6.h"

#include "game/cas/CasEvents.h"

// Picks the clip and the pose for the part on screen. 0x21 and 0x22 show the Sim's back, 0x1F and
// 0x20 turn it to the front again.
void CasSimRenderer::HandleEventChangeFocus(const CasEventChangeFocus &event)
{
    if (event.GetNewFocus() == 0x21 || event.GetNewFocus() == 0x22) {
        if (mFocus != 0x21 && mFocus != 0x22)
            mRotation = 3.141592f;
    }
    if (event.GetNewFocus() == 0x1f || event.GetNewFocus() == 0x20) {
        if (mFocus == 0x21 || mFocus == 0x22)
            mRotation = 0.0f;
    }
    mFocus = event.GetNewFocus();
    switch (event.GetNewFocus()) {
    case 0:
    case 1:
        mIdleAnimation = mAnimations[10];
        break;
    case 2:
        mIdleAnimation = mAnimations[7];
        break;
    case 3:
        mIdleAnimation = mAnimations[15];
        break;
    case 0x31:
        mIdleAnimation = mAnimations[34];
        break;
    default:
        mIdleAnimation = mAnimations[0];
        break;
    }
    switch (event.GetNewFocus()) {
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
        mFlags.setFlag(5, true);
        break;
    default:
        mFlags.setFlag(5, false);
        break;
    }
    switch (event.GetNewFocus()) {
    case 0x12:
    case 0x13:
    case 0x17:
    case 0x18:
    case 0x19:
    case 0x1a:
    case 0x1b:
    case 0x1c:
    case 0x1d:
    case 0x1e:
    case 0x1f:
    case 0x20:
    case 0x21:
    case 0x22:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2a:
    case 0x2b:
    case 0x2c:
    case 0x2d:
    case 0x2e:
    case 0x2f:
        mFlags.setFlag(6, false);
        break;
    default:
        mFlags.setFlag(6, true);
        break;
    }
}

// The data thread's part of a clothing change.
void CasSimRenderer::ChangeClothingOnOtherThread()
{
    mModel->ChangeClothing(false, false);
}

// The clip a personality trait has: the table's entries from 0x17.
void CasSimRenderer::PlayPersonalityAnim(s16 trait)
{
    mFlags.setFlag(10, true);
    switch ((u32)trait) {
    case 0:
        field_0x110 = mAnimations[0x17];
        break;
    case 1:
        field_0x110 = mAnimations[0x18];
        break;
    case 2:
        field_0x110 = mAnimations[0x19];
        break;
    case 3:
        field_0x110 = mAnimations[0x1a];
        break;
    case 4:
        field_0x110 = mAnimations[0x1b];
        break;
    case 5:
        field_0x110 = mAnimations[0x1c];
        break;
    case 6:
        field_0x110 = mAnimations[0x1d];
        break;
    case 7:
        field_0x110 = mAnimations[0x1e];
        break;
    case 8:
        field_0x110 = mAnimations[0x1f];
        break;
    case 9:
        field_0x110 = mAnimations[0x20];
        break;
    default:
        mFlags.setFlag(10, false);
        break;
    }
}
