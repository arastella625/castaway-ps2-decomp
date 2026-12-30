#include "engine/utility/Fade.h"
#include "common/EVec3.h"

void PyramidFade::SetEnabled(bool enabled) {
    if (enabled != mEnabled) {
        mEnabled = enabled;
        DeriveDepthData();
    }
}

void HeightFade::Setup(const EVec3& pos) {
    f32 height = pos.z;

    mHeight = height;
    mFade = 0.0f;
    if (height < 2.5f) {
        mFade = 1.0f;
    } else if (height < 3.0f) {
        mFade = 1.0f - (height - 2.5f) / 0.5f;
    }
}

void HeightFade::SetCeilingForceInvisible(bool on) {
    mCeilingForceInvisible = on;
}
