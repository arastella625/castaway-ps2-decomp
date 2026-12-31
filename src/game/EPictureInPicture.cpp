// The game calls the tile's copies.
#define CTILEPT_DECLARE_ONLY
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
#include "common/EBoundSphere.h"
#include "engine/graphics/ERC.h"
#include "engine/utility/Fade.h"
#include "game/EHouse.h"
#include "game/ISimInstance.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"

void SetupInterestFade(); // 0x3176B8, Wii's name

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

// A pixel of the 640 by 448 screen, in the window's 0 to 1.
#define SCREEN_PIXEL_X (1.0f / 640.0f)
#define SCREEN_PIXEL_Y (1.0f / 448.0f)

// EHouse::Draw's body, which PS2 has inline here. Name ours.
static inline void DrawHouse(EHouse *house, ERC *erc)
{
    if (house->mLevel) {
        SetupInterestFade();
        house->mWalls->UpdateWallFade(0);
        house->mLevel->Draw(erc);
    }
}

// The lot once more through a window of its own, looking down at the object from its left, with
// the walls and ceilings out of the way; then the eight pieces of the frame around it. The first
// quarter of a second only sets the camera.
void EPictureInPicture::Draw(ERC *erc)
{
    if (!mActive)
        return;
    cXObject *object = GetObjectModule()->GetObjectFromID(mObjectID);
    if (!object || !object->IsInWorldOutOfLine()) {
        mObject = 0;
        return;
    }
    // The call's declared type is the instance's second base, but what comes back is the whole.
    ISimInstance *instance = (ISimInstance *)object->GetISimInstance();
    EBoundSphere sphere;
    EVec3 target;
    if (!instance) {
        target = object->GetCTilePt().GetEVec3M();
        sphere.mCenter = object->GetCTilePt().GetEVec3M();
        sphere.mRadius = 2.0f;
    } else {
        target = instance->GetObCenter();
        instance->GetBoundSphere(sphere);
    }
    f32 radius = sphere.mRadius;
    if (radius < 2.0f)
        radius = 2.0f;
    f32 distance = radius * 0.5f;
    EVec3 eye(target);
    eye.x -= distance * 7.5f;
    eye.y -= distance * 15.0f;
    eye.z += distance * 15.0f;
    EVec3 up;
    up.x = up.y = 0.0f;
    up.z = 1.0f;
    mWindow.SetLookAt(eye, target, up);

    TRect<f32> rect = GetPIPRect();
    rect.left = ClampToPixelX(rect.left);
    rect.right = ClampToPixelX(rect.right);
    rect.top = ClampToPixelY(rect.top);
    rect.bottom = ClampToPixelY(rect.bottom);
    mWindow.SetViewport(rect);
    if (mTime < 0.25f)
        return;

    rect.bottom -= SCREEN_PIXEL_Y;
    rect.right -= SCREEN_PIXEL_X;
    EWindow *window = EWindow::m_pCurrentWindow;
    EWindow *window3D = EWindow::m_pCurrent3DWindow;
    mWindow.Select(erc);
    erc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    g_heightFade.SetCeilingForceInvisible(true);
    DrawHouse(_globals.mHouse, erc);
    g_heightFade.SetCeilingForceInvisible(_globals.mHouse->mWallMode == 2);
    erc->ModelMatrixId();
    if (window3D)
        window3D->Select(erc);
    else if (window)
        window->Select(erc);

    EVec2 from;
    EVec2 to;
    if (mShaders[0] && mShaders[1] && mShaders[2] && mShaders[3] && mShaders[4] && mShaders[5] &&
        mShaders[6] && mShaders[7]) {
        mShaders[4]->Select(erc, 0);
        from.x = rect.left + 11 * SCREEN_PIXEL_X;
        to.x = rect.right - 5 * SCREEN_PIXEL_X;
        from.y = rect.top - 5 * SCREEN_PIXEL_Y;
        to.y = rect.top + 11 * SCREEN_PIXEL_Y;
        erc->Rect(from, to, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
        mShaders[5]->Select(erc, 0);
        from.x = rect.left + 11 * SCREEN_PIXEL_X;
        to.x = rect.right - 5 * SCREEN_PIXEL_X;
        from.y = rect.bottom - 6 * SCREEN_PIXEL_Y;
        to.y = rect.bottom + 10 * SCREEN_PIXEL_Y;
        erc->Rect(from, to, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
        mShaders[6]->Select(erc, 0);
        from.x = rect.left - 5 * SCREEN_PIXEL_X;
        to.x = rect.left + 11 * SCREEN_PIXEL_X;
        from.y = rect.top + 11 * SCREEN_PIXEL_Y;
        to.y = rect.bottom - 6 * SCREEN_PIXEL_Y;
        erc->Rect(from, to, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
        mShaders[7]->Select(erc, 0);
        from.x = rect.right - 5 * SCREEN_PIXEL_X;
        to.x = rect.right + 11 * SCREEN_PIXEL_X;
        from.y = rect.top + 11 * SCREEN_PIXEL_Y;
        to.y = rect.bottom - 6 * SCREEN_PIXEL_Y;
        erc->Rect(from, to, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
        mShaders[0]->Select(erc, 0);
        from.x = rect.left - 5 * SCREEN_PIXEL_X;
        to.x = rect.left + 11 * SCREEN_PIXEL_X;
        from.y = rect.top - 5 * SCREEN_PIXEL_Y;
        to.y = rect.top + 11 * SCREEN_PIXEL_Y;
        erc->Rect(from, to, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
        mShaders[1]->Select(erc, 0);
        from.x = rect.right - 5 * SCREEN_PIXEL_X;
        to.x = rect.right + 11 * SCREEN_PIXEL_X;
        from.y = rect.top - 5 * SCREEN_PIXEL_Y;
        to.y = rect.top + 11 * SCREEN_PIXEL_Y;
        erc->Rect(from, to, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
        mShaders[2]->Select(erc, 0);
        from.x = rect.left - 5 * SCREEN_PIXEL_X;
        to.x = rect.left + 11 * SCREEN_PIXEL_X;
        from.y = rect.bottom - 6 * SCREEN_PIXEL_Y;
        to.y = rect.bottom + 10 * SCREEN_PIXEL_Y;
        erc->Rect(from, to, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
        mShaders[3]->Select(erc, 0);
        from.x = rect.right - 5 * SCREEN_PIXEL_X;
        to.x = rect.right + 11 * SCREEN_PIXEL_X;
        from.y = rect.bottom - 6 * SCREEN_PIXEL_Y;
        to.y = rect.bottom + 10 * SCREEN_PIXEL_Y;
        erc->Rect(from, to, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
    }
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
inline TRect<f32> EPictureInPicture::GetPIPRectInline()
{
    TRect<f32> rect;
    f32 width = (mSize + 1) * 0.1f;
    f32 height = width * _pGfx->GetScreenAspect();
    rect.left = 0.03125f;
    rect.right = 0.03125f + width;
    rect.top = 0.0446428582f;
    rect.bottom = 0.0446428582f + height;
    return rect;
}

TRect<f32> EPictureInPicture::GetPIPRect()
{
    return GetPIPRectInline();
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

// The inset's camera window: 45 degrees over the screen's aspect, in the size's tenths.
void EPictureInPicture::setupPortal()
{
    TRect<f32> rect = GetPIPRectInline();
    f32 size = (mSize + 1) * 0.1f;
    f32 aspect = _pGfx->GetScreenAspect();
    mWindow.SetViewport(rect);
    mWindow.SetProjection(45.0f / aspect * size, 1.0f, 1.0f, 200.0f);
}
