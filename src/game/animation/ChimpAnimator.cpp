#include "game/animation/ChimpAnimator.h"

void ChimpAnimator::DrawCensor(ERC *erc)
{
}

f32 ChimpAnimator::GetMinWalkTurnRadius() const
{
    return 0.12125f;
}

bool ChimpAnimator::IsSmoothRouteEnabled()
{
    return false;
}

void ChimpAnimator::handleMoodAnimations()
{
}

// The chimp's route speed for each walk/run style, in sixteenths of a tile per second: walk 16
// (1 tile a second), run 72 (4.5 tiles), sidestep 24. Styles 3 and 4 use the clip speeds.
f32 ChimpAnimator::GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style)
{
    f32 velocity = 16.0f;
    switch (style) {
    case 0:
    case 8:
        velocity = 16.0f;
        break;
    case 3:
        velocity = mClipVelocity[5];
        break;
    case 4:
        velocity = mClipVelocity[6];
        break;
    case 1:
    case 2:
    case 9:
        velocity = 72.0f;
        break;
    case 5:
    case 7:
        velocity = 0.0f;
        break;
    case 6:
        velocity = 24.0f;
        break;
    }
    return velocity;
}

// The facing, kept in (-pi, pi].
void ChimpAnimator::UpdateSimDirection(f32 direction)
{
    mRealDir = direction;
    while (mRealDir > 3.14159265f)
        mRealDir -= 6.2831853f;
    while (mRealDir <= -3.14159265f)
        mRealDir += 6.2831853f;
}

f32 ChimpAnimator::GetWalkToRunDistance()
{
    return 8.0f;
}

f32 ChimpAnimator::GetRunToWalkDistance()
{
    return 64.0f;
}

// Three bone indices per IK chain (0 to 3). The Wii calls SAnimator2's version first, which
// clears them; PS2 has the three stores inline.
void ChimpAnimator::GetAllIKBoneIndices(SAnimator2::eIKBones bones, u32 &a, u32 &b, u32 &c)
{
    a = 0;
    b = 0;
    c = 0;
    switch (bones) {
    case 0:
        a = 0x10;
        b = 0x11;
        c = 0x12;
        break;
    case 1:
        a = 0x2;
        b = 0x3;
        c = 0x4;
        break;
    case 2:
        a = 0x2f;
        b = 0x30;
        c = 0x31;
        break;
    case 3:
        a = 0x7;
        b = 0x8;
        c = 0x9;
        break;
    }
}
