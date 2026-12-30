#include "game/animation/BoarAnimator.h"

// The boar's route speed for each walk/run style, in sixteenths of a tile per second: walk 28.8
// (1.8 tiles a second), run 64 (4 tiles). Styles 3 and 4 use the speed measured from their clips.
// This was first matched as AdultSimAnimator's; the adult's reads the tweak values instead
// (AdultSimAnimator.cpp), and 0x4A7B18, whose slot 53 this is, is the boar's vtable.
f32 BoarAnimator::GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style)
{
    f32 velocity = 28.8f;
    switch (style) {
    case 0:
    case 8:
    case 9:
        velocity = 28.8f;
        break;
    case 3:
        velocity = mClipVelocity[5];
        break;
    case 4:
        velocity = mClipVelocity[6];
        break;
    case 1:
    case 2:
        velocity = 64.0f;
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

void BoarAnimator::DrawCensor(ERC *erc)
{
}

f32 BoarAnimator::GetMinWalkTurnRadius() const
{
    return 0.12125f;
}

f32 BoarAnimator::GetFrontBackMulFactorForRaycast()
{
    return 2.0f;
}

bool BoarAnimator::IsSmoothRouteEnabled()
{
    return false;
}

void BoarAnimator::handleMoodAnimations()
{
}

f32 BoarAnimator::GetWalkToRunDistance()
{
    return 8.0f;
}

f32 BoarAnimator::GetRunToWalkDistance()
{
    return 64.0f;
}

// The facing, kept in (-pi, pi].
void BoarAnimator::UpdateSimDirection(f32 direction)
{
    mRealDir = direction;
    while (mRealDir > 3.14159265f)
        mRealDir -= 6.2831853f;
    while (mRealDir <= -3.14159265f)
        mRealDir += 6.2831853f;
}

// Three bone indices per IK chain (0 to 3). The Wii calls SAnimator2's version first, which
// clears them; PS2 has the three stores inline.
void BoarAnimator::GetAllIKBoneIndices(SAnimator2::eIKBones bones, u32 &a, u32 &b, u32 &c)
{
    a = 0;
    b = 0;
    c = 0;
    switch (bones) {
    case 0:
        a = 0x12;
        b = 0x13;
        c = 0x14;
        break;
    case 1:
        a = 0x3;
        b = 0x4;
        c = 0x5;
        break;
    case 2:
        a = 0x27;
        b = 0x28;
        c = 0x29;
        break;
    case 3:
        a = 0x9;
        b = 0xa;
        c = 0xb;
        break;
    }
}
