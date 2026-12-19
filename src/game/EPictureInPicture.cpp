#include "game/EPictureInPicture.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/animation/SAnimator2.h" // CallFabsf

// The view closes when the HUD hides, when field_0x4 is cleared, when a set duration has run
// out, or after 120 seconds in any case.
void EPictureInPicture::Update()
{
    if (mActive) {
        if (_gd.mHud->ShouldH2DBeVisible() != true || !field_0x4) {
            resetPiP();
            return;
        }
        if (mDuration > 0.001f) {
            mTime += _dt;
            if (mTime >= mDuration || mTime > 120.0f)
                resetPiP();
        }
    }
}

// Half a pixel in, scaled to the 320 pixels across, and back: the screen is 0 to 1 wide.
f32 EPictureInPicture::ClampToPixelX(f32 x)
{
    x += 0.00078125f;
    x *= 320.0f;
    x = CallFabsf(x);
    x *= 1.0f / 320.0f;
    x += 0.00078125f;
    return x;
}

// The same for the 448 lines down.
f32 EPictureInPicture::ClampToPixelY(f32 y)
{
    y += 0.5f / 448.0f;
    y *= 448.0f;
    y = CallFabsf(y);
    y *= 1.0f / 448.0f;
    y += 0.5f / 448.0f;
    return y;
}

void EPictureInPicture::resetPiP()
{
    mActive = 0;
    field_0x4 = 0;
    field_0x8 = 1;
    field_0xc = 0;
    field_0x10 = 0;
    field_0x110 = 0;
    mTime = 0.0f;
    mDuration = 0.0f;
    field_0x120 = 0;
}
