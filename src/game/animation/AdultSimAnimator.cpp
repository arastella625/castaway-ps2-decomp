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
