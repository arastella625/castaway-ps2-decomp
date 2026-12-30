#include "game/animation/AwarenessManager.h"

#include "game/animation/AdultSimAnimator.h"
#include "game/animation/TweakTools.h"
#include "game/simulator/core2/cXPerson.h"

// What follows the animation state. In a file of its own for its jump table.

// The clip that shows the awareness fits only some animation states. On the whole body when the
// Sim wears its own clothes and the state allows it, else on the upper body.
void AwarenessManager::handlePassiveInfluenceAnimation(u32 state)
{
    if (!(mFlags & 0x100))
        return;
    switch (state) {
    case 0:
    case 7:
    case 8:
    case 9:
        if (mPerson->GetData(2) == 0) {
            mController->SetTrackBlendFactors((eTrackFlags)0x200, 0);
            mController->SetTrackBlendSmooth((eTrackFlags)0x200, 1.0f, BlendingTweakTool::kAwarenessBlendTime, 0.01f);
        } else if (mPerson->GetIdleState() == 0) {
            mController->SetTrackBlendFactors((eTrackFlags)0x200, AdultSimAnimator::s_UpperBodyIndexArray);
            mController->SetTrackBlendSmooth((eTrackFlags)0x200, 1.0f, BlendingTweakTool::kAwarenessBlendTime, 0.01f);
        } else {
            StopPassiveInfluenceAnimation();
        }
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 0xc:
    case 0xd:
    case 0xe:
    case 0xf:
    case 0x11:
        mController->SetTrackBlendFactors((eTrackFlags)0x200, AdultSimAnimator::s_UpperBodyIndexArray);
        mController->SetTrackBlendSmooth((eTrackFlags)0x200, 1.0f, BlendingTweakTool::kAwarenessBlendTime, 0.01f);
        break;
    case 5:
    case 6:
    case 0xa:
    case 0x10:
        StopPassiveInfluenceAnimation();
        break;
    }
}
