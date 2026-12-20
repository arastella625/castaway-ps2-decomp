#include "game/animation/AdultSimAnimator.h"
#include "game/animation/TweakTools.h"

// A grown-up Sim's route speed for each walk/run style, in sixteenths of a tile per second, from
// the tweak values: walk 28.8 (1.8 tiles a second), run 60.8 (3.8 tiles), free-move walk and run
// the same, sidestep 24. Styles 3 and 4 use the speed measured from their clips.
f32 AdultSimAnimator::GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style)
{
    f32 velocity = MiscTweakTool::kSimMoveWalkVelocity;
    switch (style) {
    case 0:
        velocity = MiscTweakTool::kSimMoveWalkVelocity;
        break;
    case 8:
        velocity = DirectControlTweakTool::kFreeMoveWalkVelocity;
        break;
    case 3:
        velocity = mClipVelocity[5];
        break;
    case 4:
        velocity = mClipVelocity[6];
        break;
    case 1:
    case 2:
        velocity = MiscTweakTool::kSimMoveRunVelocity;
        break;
    case 9:
        velocity = DirectControlTweakTool::kFreeMoveRunVelocity;
        break;
    case 5:
    case 7:
        velocity = 0.0f;
        break;
    case 6:
        velocity = DirectControlTweakTool::kRoutingSidestepVelocity;
        break;
    }
    return velocity;
}

// Three bone indices per IK chain (0 to 3). The Wii calls SAnimator2's version first, which
// clears them; PS2 has the three stores inline.
void AdultSimAnimator::GetAllIKBoneIndices(SAnimator2::eIKBones bones, u32 &a, u32 &b, u32 &c)
{
    a = 0;
    b = 0;
    c = 0;
    switch (bones) {
    case 0:
        a = 0x28;
        b = 0x29;
        c = 0x2a;
        break;
    case 1:
        a = 0x4;
        b = 0x5;
        c = 0x6;
        break;
    case 2:
        a = 0x30;
        b = 0x31;
        c = 0x32;
        break;
    case 3:
        a = 0x8;
        b = 0x9;
        c = 0xa;
        break;
    }
}
