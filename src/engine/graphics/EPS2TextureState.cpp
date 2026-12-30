#include "engine/graphics/EPS2TextureState.h"

extern "C" f32 logf(f32 x); // 0x47AD40

void EPS2TextureState::SetScreenshotScale(f32 scale)
{
    mScreenshotBias = -logf(scale) / logf(2.0f);
}
