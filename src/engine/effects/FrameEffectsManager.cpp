#include "engine/effects/FrameEffectsManager.h"

void FrameEffect::Enable(bool enable)
{
    if (!enable && mState == 1)
        return;
    int state = enable ? 2 : 8;
    mState = state;
    OnStateChange(state);
    field_0x8 = 0.0f;
}

FrameEffect *FrameEffectsManager::DepthOfFieldObject()
{
    return mDepthOfField;
}
