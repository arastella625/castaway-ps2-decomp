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

void FrameEffectsManager::Init()
{
    mMotionBlur = new MotionBlurPS2;
    mBloom = new BloomPS2;
    mDepthOfField = new DepthOfFieldPS2;
}

FrameEffect *FrameEffectsManager::DepthOfFieldObject()
{
    return mDepthOfField;
}
