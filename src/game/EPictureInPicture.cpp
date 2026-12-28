#include "game/EPictureInPicture.h"
#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/animation/SAnimator2.h" // CallFabsf
#include "base/core/ewcs.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERFont.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EFontManager.h"
#include "engine/manager/EShaderManager.h"
#include "game/simulator/core/cXObject.h"

// The caption's font at 36 by 1, and the frame's shaders.
EPictureInPicture::EPictureInPicture()
{
    resetPiP();
    mFont = 0;
    mFont = (ERFont *)_fontman.AddRef(0x67F664FB, 0, 0);
    mFont->SetSize(36.0f, 1.0f, true);
    mFont->LoadFont();
    mObjectID = -1;
    mShaders[0] = (ERShader *)_shaderman.AddRef(0xE5FF60A8, 0, 0);
    mShaders[1] = (ERShader *)_shaderman.AddRef(0x1FF05DCB, 0, 0);
    mShaders[2] = (ERShader *)_shaderman.AddRef(0xF967D57F, 0, 0);
    mShaders[3] = (ERShader *)_shaderman.AddRef(0x0368E81C, 0, 0);
    mShaders[4] = (ERShader *)_shaderman.AddRef(0x4AAC3900, 0, 0);
    mShaders[5] = (ERShader *)_shaderman.AddRef(0x98374181, 0, 0);
    mShaders[6] = (ERShader *)_shaderman.AddRef(0x8E36B498, 0, 0);
    mShaders[7] = (ERShader *)_shaderman.AddRef(0x81950BA3, 0, 0);
}

// The view closes when the HUD hides, when mObject is cleared, when a set duration has run
// out, or after 120 seconds in any case.
void EPictureInPicture::Update()
{
    if (mActive) {
        if (_gd.mHud->ShouldH2DBeVisible() != true || !mObject) {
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
    ResetInline();
}

// In screen units from the top left corner: (mSize + 1) tenths of the screen wide, and as tall
// as the screen's aspect makes that.
TRect<f32> EPictureInPicture::GetPIPRect()
{
    TRect<f32> rect;
    f32 width = (mSize + 1) * 0.1f;
    f32 height = width * _pGfx->GetScreenAspect();
    rect.left = 0.03125f;
    rect.top = 0.0446428582f;
    rect.right = 0.03125f + width;
    rect.bottom = 0.0446428582f + height;
    return rect;
}

// Showing the object already shown starts it again; show false closes the view. A view
// already open stays as it is.
void EPictureInPicture::DoPictureInPicture(bool show, cXObject *object, bool b, int durationMs,
                                           int c, int size, bool d, bool keep, const u16 *text,
                                           bool e)
{
    if (show == true && mObject == object)
        ResetInline();
    if (!show) {
        ResetInline();
        return;
    }
    if (keep == true || mActive == true)
        return;
    mActive = true;
    mObject = object;
    mObjectID = object->GetID();
    field_0x8 = c;
    mSize = size;
    if (text && ewcslen(text)) {
        ewcscpy(mText, text);
        mHasText = true;
    } else {
        mHasText = false;
    }
    if (durationMs > 0)
        mDuration = durationMs * 0.001f;
    else
        mDuration = -1.0f;
    field_0x120 = e;
    setupPortal();
}

EPictureInPicture::~EPictureInPicture()
{
    RESOURCE_DELREF(mFont);
}
