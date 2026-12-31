#include "engine/graphics/EWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERenderSurface.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/graphics/EPS2TextureState.h"
#include "base/core/engine/dependencies/EAHeap.h"

// The class's operator delete, inlined into the deleting destructor.
inline void EWindow::operator delete(void *block)
{
    MainHeap()->Free(block);
}

// Wii: the three rectangles start as the unit square, then the matrix and clip are built.
EWindow::EWindow()
{
    mOutputCoords = mInputCoords = mClip = TRect<f32>(0, 0, 1, 1);
    mVisible = true;
    CalcWindowMat();
    CalcClip();
    mSurfaceIndex = 5;
    mSurface = 0;
}

// Wii: a window being destroyed stops being the current one.
EWindow::~EWindow()
{
    if (m_pCurrentWindow == this)
        m_pCurrentWindow = 0;
    if (m_pCurrent3DWindow == this)
        m_pCurrent3DWindow = 0;
}

void EWindow::WindowMatrixChanged()
{
}

void EWindow::InputCoordinatesChanged()
{
}

void EWindow::OutputCoordinatesChanged()
{
}

EWindow *EWindow::Cast3DWindow()
{
    return 0;
}

// Wii: a new surface (or index) moves the output to the surface's rectangle, or for none to
// the screen's, scaled for a screenshot.
void EWindow::SetRenderSurface(ERenderSurface *surface, int index)
{
    if (mSurface != surface || mSurfaceIndex != index) {
        mSurface = surface;
        mSurfaceIndex = index;
        TRect<f32> rect;
        if (surface) {
            surface->GetOutputRect(rect);
        } else {
            _pGfx->GetOutputRect(rect, index);
            ScaleOutputRectForScreenshot(&rect);
        }
        SetOutputCoordinates(rect);
    }
}

// Wii: on, the tile grid's size and this tile's position; off, no scale and no offset.
void EWindow::ScaleForScreenshot(bool enable, int scaleX, int scaleY, int offsetX, int offsetY)
{
    if (enable) {
        m_globalScale = EVec3(scaleX, scaleY, 1.0f);
        m_globalOffset = EVec3(offsetX, offsetY, 0);
    } else {
        m_globalScale = EVec3(1.0f, 1.0f, 1.0f);
        m_globalOffset = EVec3(0, 0, 0);
    }
}

// Wii: grows the rectangle by the scale, then moves it back by the offset in its own size.
static inline void ScaleRectForScreenshot(TRect<f32> *rect)
{
    f32 width = rect->right - rect->left;
    f32 height = rect->bottom - rect->top;
    rect->right += width * (EWindow::m_globalScale.x - 1.0f);
    rect->bottom += height * (EWindow::m_globalScale.y - 1.0f);
    f32 offsetX = width * EWindow::m_globalOffset.x;
    f32 offsetY = height * EWindow::m_globalOffset.y;
    rect->left -= offsetX;
    rect->right -= offsetX;
    rect->top -= offsetY;
    rect->bottom -= offsetY;
}

void EWindow::ScaleOutputRectForScreenshot(TRect<f32> *rect)
{
    ScaleRectForScreenshot(rect);
}

// Wii: SetClip, with CalcClip inlined there and called here.
void EWindow::SetClip(const TRect<f32> &rect)
{
    mClip = rect;
    CalcClip();
}

// Wii: a new output rectangle rebuilds the matrix and the clip, then tells the subclass.
void EWindow::SetOutputCoordinates(const TRect<f32> &rect)
{
    if (mOutputCoords != rect) {
        mOutputCoords = rect;
        CalcWindowMat();
        CalcClip();
        OutputCoordinatesChanged();
    }
}

// The matrix that takes the input rectangle to the output one: moves the input's corner to the
// origin, scales and moves again. An empty side scales by 1.
void EWindow::CalcWindowMat()
{
    f32 width = mInputCoords.Width();
    f32 height = mInputCoords.Height();
    f32 scaleX, scaleY;
    if (width == 0.0f)
        scaleX = 1.0f;
    else
        scaleX = mOutputCoords.Width()
            / width;
    if (height == 0.0f)
        scaleY = 1.0f;
    else
        scaleY = mOutputCoords.Height()
            / height;
    mWindowMat.Translate(EVec3(-mInputCoords.left, -mInputCoords.top, 0.0f));
    mWindowMat.PostScale(EVec3(scaleX, scaleY, 1.0f));
    mWindowMat.PostTranslate(EVec3(mOutputCoords.left, mOutputCoords.top, 0.0f));
    WindowMatrixChanged();
}

// Wii: the clip rectangle through the window matrix's scale and translation, then that
// clamped to the output rectangle, which may run either way on each axis. The game's max.s
// and min.s come from g++'s minimum and maximum operators (>? and <?); the Wii compares and
// branches instead.
void EWindow::CalcClip()
{
    mCalcClip.left = mClip.left * mWindowMat.m[0][0] + mWindowMat.m[3][0];
    mCalcClip.top = mClip.top * mWindowMat.m[1][1] + mWindowMat.m[3][1];
    mCalcClip.right = mClip.right * mWindowMat.m[0][0] + mWindowMat.m[3][0];
    mCalcClip.bottom = mClip.bottom * mWindowMat.m[1][1] + mWindowMat.m[3][1];
    if (mOutputCoords.right > mOutputCoords.left) {
        mScreenClip.left = mOutputCoords.left >? mCalcClip.left;
        mScreenClip.right = mOutputCoords.right <? mCalcClip.right;
    } else {
        mScreenClip.left = mOutputCoords.left <? mCalcClip.left;
        mScreenClip.right = mOutputCoords.right >? mCalcClip.right;
    }
    if (mOutputCoords.bottom > mOutputCoords.top) {
        mScreenClip.top = mOutputCoords.top >? mCalcClip.top;
        mScreenClip.bottom = mOutputCoords.bottom <? mCalcClip.bottom;
    } else {
        mScreenClip.top = mOutputCoords.top <? mCalcClip.top;
        mScreenClip.bottom = mOutputCoords.bottom >? mCalcClip.bottom;
    }
}

// Wii too: makes this the current window: its surface, its scissor rectangle and its matrix.
void EWindow::Select(ERC *rc)
{
    TRect<f32> output, clip;
    TRect<f32> rect;
    if (mVisible || !mSurface) {
        if (mSurface) {
            mSurface->GetOutputRect(rect);
        } else {
            _pGfx->GetOutputRect(rect, mSurfaceIndex);
            output = mOutputCoords;
            clip = mScreenClip;
            ScaleRectForScreenshot(&rect);
        }
        SetOutputCoordinates(rect);
        mVisible = false;
    }
    m_pCurrentWindow = this;
    m_pCurrent3DWindow = Cast3DWindow();
    rc->RenderSurface(mSurface, mSurfaceIndex);
    if (!mSurface) {
        gTextureState.SetScreenshotScale(m_globalScale.x);
        if (output == clip) {
            TRect<f32> screen;
            _pGfx->GetOutputRect(screen, mSurfaceIndex);
            _pGfx->GetScissorRect(&rect, screen, screen);
        } else {
            _pGfx->GetScissorRect(&rect, clip, output);
            TRect<f32> screen;
            _pGfx->GetScissorRect(&screen, output, output);
            rect.left *= m_globalScale.x;
            rect.top *= m_globalScale.y;
            rect.right *= m_globalScale.x;
            rect.bottom *= m_globalScale.y;
            f32 offsetX = (screen.right - screen.left + 1.0f) * m_globalOffset.x;
            f32 offsetY = (screen.bottom - screen.top + 1.0f) * m_globalOffset.y;
            rect.left -= offsetX;
            rect.top -= offsetY;
            rect.right -= offsetX;
            rect.bottom -= offsetY;
        }
    } else {
        _pGfx->GetScissorRect(&rect, mScreenClip, mOutputCoords);
    }
    rc->Scissor(&rect);
    rc->WindowMatrix(&mWindowMat);
    EShader::m_gLastShaderSet = 0;
}
