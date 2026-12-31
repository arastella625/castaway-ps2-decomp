#include "engine/graphics/EGraphics.h"
#include "engine/graphics/EDLInline.h"
#include "engine/graphics/ERFont.h"
#include "engine/graphics/ERShader.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "game/level/EResourceManager.h"
#include "common/StringFunctions.h"
#include "engine/core/EApp.h"
#include "engine/core/EEngine.h"
#include "engine/graphics/EScheduler.h"
#include "engine/graphics/EWindow.h"
#include "engine/graphics/ETexture.h"
#include "engine/graphics/ERenderSurface.h"
#include "engine/graphics/EViewport.h"
#include "engine/manager/EFontManager.h"
#include "engine/resource/ERTexture.h"

// Wii: _evenodd, which of the two frame buffers is drawn.
extern int _evenodd; // 0x49FDB4

// The times DrawTiming shows. Wii's names for the first three; the last two are ours, from the
// labels "Ren:" and "Vrt:".
extern int _fps;            // 0x49FDD0
extern f32 _cputime;        // 0x49FDD4
extern f32 _retracetime;    // 0x57B2D4
extern f32 _rendertime;     // 0x49FDE0
extern int _verticesDrawn;  // 0x4A3F40

EGraphics::EGraphics() : EGlobalManagerClient(4)
{
    // The Wii's order (its constructor stores in this order).
    mInFrame = 0;
    mInitialized = 0;
    mFrameBufferClearRequestFlag = 1;
    mFrameBufferClearFlag = 1;
    mBackgroundColor = EVec3(0.0f);
    mBackgroundAlpha = 0xFF;
    mActualScreenYSize = -1;
    mActualScreenXSize = -1;
    mScreenYOffset = 0;
    mScreenXOffset = 0;
    mShaderCount = 0;
    mTextureCount = 0;
    field_0x3c = 0;
    mRenderSurfaceCount = 0;
    field_0x28 = -1;
    field_0x2c = -1;
    field_0x98 = 0;
    mTimingFont = 0;
    mOpenRC = 0;
    mDisplayTiming = 0;
    field_0x2ac = 0;
}

// The pool the game allocates display lists from first. Wii: g_poolDL.
EDL *EGraphics::AllocDL(RCMode mode)
{
    return new EDL(0x1000);
}

// Wii: the same arithmetic. Clip space runs from -1 to 1, so half the rectangle is the scale
// and its centre the offset; y is flipped.
void EGraphics::ComputeViewport(EViewport &viewport, const TRect<f32> &rect)
{
    f32 farZ = GetFarZVal();
    f32 nearZ = GetNearZVal();
    f32 halfZ = (farZ - nearZ) * 0.5f;
    f32 halfWidth = (rect.right - rect.left) * 0.5f;
    f32 halfHeight = (rect.bottom - rect.top) * 0.5f;
    viewport.mScale.x = halfWidth;
    viewport.mScale.y = -halfHeight;
    viewport.mOffset.x = halfWidth + rect.left;
    viewport.mOffset.y = halfHeight + rect.top;
    viewport.mScale.z = halfZ;
    viewport.mOffset.z = nearZ + halfZ;
    viewport.mScale.w = 1.0f;
    viewport.mOffset.w = 0.0f;
}

// The base's inline destructor is all there is: the copy stores EGlobalManagerClient's vtable
// and calls its ShutdownIfIncomplete.
EGraphics::~EGraphics()
{
}

bool EGraphics::ManagedStartup()
{
    return true;
}

void EGraphics::ManagedShutdown()
{
}

void EGraphics::Shutdown()
{
}

void EGraphics::SetBackgroundColor(const EVec3 &color, int alpha, bool clear)
{
    mBackgroundColor = color;
    mBackgroundAlpha = alpha;
    mFrameBufferClearRequestFlag = clear;
}

void EGraphics::GetBackgroundColor(EVec3 &color, int &alpha)
{
    color = mBackgroundColor;
    alpha = mBackgroundAlpha;
}

ETexture *EGraphics::GetShadowMapTexture()
{
    return 0;
}

ERenderSurface *EGraphics::GetShadowMapRenderSurface()
{
    return 0;
}

u32 EGraphics::FrameBufferClearFlag()
{
    return mFrameBufferClearFlag;
}

u32 EGraphics::FrameBufferClearRequestFlag()
{
    return mFrameBufferClearRequestFlag;
}

void EGraphics::GetOutputRect(TRect<f32> &rect, int index)
{
    rect.left = 0.0f;
    rect.top = 0.0f;
    rect.right = mActualScreenXSize;
    rect.bottom = mActualScreenYSize;
}

void EGraphics::GetScissorRect(TRect<f32> *out, TRect<f32> &rect, TRect<f32> &viewport)
{
    *out = rect;
}

void EGraphics::DrawCensorRects(ERC *rc)
{
}

ETexture *EGraphics::GetFrameBufferTexture(int index)
{
    return 0;
}

ETexture *EGraphics::GetDepthBufferTexture()
{
    return 0;
}

bool EGraphics::NeedFlushToDestroy(EDL *dl)
{
    return true;
}

bool EGraphics::NeedFlushToDestroy(ETexture *texture)
{
    return true;
}

bool EGraphics::NeedFlushToDestroy(ERenderSurface *surface)
{
    return true;
}

EMovie *EGraphics::CreateMovie()
{
    return PlatformCreateMovie();
}

void EGraphics::Destroy(EMovie *movie)
{
    PlatformDestroyMovie(movie);
}

bool EGraphics::NeedFlushToDestroy(EMovie *movie)
{
    return true;
}

int EGraphics::GetLargestAvailableTextureMemoryBlock()
{
    return -1;
}

bool EGraphics::NeedFlushToDestroy(EShader *shader)
{
    return true;
}

void *EGraphics::AllocVertexData(u32 size)
{
    return ModelHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

void EGraphics::FreeVertexData(void *data)
{
    ModelHeap()->Free(data);
}

f32 EGraphics::GetFarZVal()
{
    return 0.0f;
}

f32 EGraphics::GetNearZVal()
{
    return 1.0f;
}

f32 EGraphics::GetScreenAspect()
{
    return mScreenAspect;
}

// Returns the aspect it replaces: the game loads the old value into $f0 before the store.
f32 EGraphics::SetScreenAspect(f32 aspect)
{
    f32 old = mScreenAspect;
    mScreenAspect = aspect;
    return old;
}

int EGraphics::GetActualScreenXSize()
{
    return mActualScreenXSize;
}

int EGraphics::GetActualScreenYSize()
{
    return mActualScreenYSize;
}

int EGraphics::GetMaxTextureXSize()
{
    return 0x400;
}

int EGraphics::GetMaxTextureYSize()
{
    return 0x400;
}

void EGraphics::GrabFrameBufferChunk32(int x, int y, int width, int height, u32 *pixels, int *size)
{
}

// Wii: the same loop, and it clears EShader::m_gLastShaderSet so the next Select sends its state.
void EGraphics::DeselectTextures()
{
    ERC *rc = Open((RCMode)0);
    for (int stage = 0; stage < 2; stage++) {
        rc->Texture(0, stage);
    }
    Close(rc);
    EShader::m_gLastShaderSet = 0;
}

void EGraphics::DiscardAllVram()
{
}

void EGraphics::ClearStencilBuffer()
{
}

void EGraphics::DoSwapBuffer(int buffer)
{
}

void EGraphics::ProcessFrameEffects()
{
}

void EGraphics::DoSetupFrameBuffer(int buffer)
{
}

void EGraphics::SelectFrameBuffer(int buffer)
{
}

void EGraphics::FreeDL(EDL *dl, RCMode mode)
{
    delete dl;
}

ERC *EGraphics::AllocRC(RCMode mode)
{
    return new ERC;
}

void EGraphics::FreeRC(ERC *rc, RCMode mode)
{
    delete rc;
}

// The scheduler's Init decides the result.
bool EGraphics::Init()
{
    mInitialized = 1;
    SetBackgroundColor(EVec3(0.0f, 0.0f, 0.0f), 0xFF, true);
    SetUpNormalMapMatrix();
    bool ok = true;
    if (!_pSched->Init())
        ok = false;
    return ok;
}

void EGraphics::BeginFrame()
{
    _pSched->QueueSetupFrameBuffer(_evenodd);
    EWindow::m_pCurrentWindow = 0;
    mInFrame = 1;
}

void EGraphics::EndFrame()
{
    DeselectTextures();
    mInFrame = 0;
    _pEngine->FrameComplete();
    _pSched->QueueSwapBuffer(_evenodd, _pEngine->GetMinRetraces());
}

// Only the main thread flushes: it sends what the open RC has recorded, then waits.
void EGraphics::Flush()
{
    if (_pApp->IsCallingThread()) {
        if (mOpenRC && !mOpenRC->mOpenCommands)
            mOpenRC->Send();
        _pSched->Flush();
    }
}

ERC *EGraphics::Open(RCMode mode)
{
    ERC *rc = AllocRC(mode);
    if (rc) {
        rc->Init(mode);
        if (mode == 0)
            mOpenRC = rc;
    }
    return rc;
}

EDL *EGraphics::Close(ERC *rc)
{
    if (!rc)
        return 0;
    rc->Terminate();
    rc->mDL->Validate();
    EDL *dl = rc->mDL;
    RCMode mode = rc->mMode;
    FreeRC(rc, mode);
    if (mode == 0) {
        Execute(dl, true);
        mOpenRC = 0;
        return 0;
    }
    return dl;
}

void EGraphics::Execute(EDL *dl, bool wait)
{
    _pSched->QueueDisplayList(dl, wait);
}

EDL *EGraphics::AllocateDL(RCMode mode)
{
    return AllocDL(mode);
}

void EGraphics::Destroy(EDL *dl)
{
    if (dl)
        DeallocateDL(dl, (RCMode)1);
}

void EGraphics::DeallocateDL(EDL *dl, RCMode mode)
{
    FreeDL(dl, mode);
}

ETexture *EGraphics::CreateTexture(const ETextureDef &def)
{
    ETexture *texture = PlatformCreateTexture();
    if (texture) {
        mTextureCount++;
        if (texture->Create(def))
            return texture;
        Destroy(texture);
    }
    return 0;
}

// Without a renderer the texture is left alone and still counted.
void EGraphics::Destroy(ETexture *texture)
{
    if (texture && _pRend) {
        PlatformDestroyTexture(texture);
        mTextureCount--;
    }
}

EShader *EGraphics::CreateShader(EShaderDef &def)
{
    EShader *shader = PlatformCreateShader();
    if (shader) {
        mShaderCount++;
        if (shader->Create(def))
            return shader;
        Destroy(shader);
    }
    return 0;
}

void EGraphics::Destroy(EShader *shader)
{
    if (shader) {
        PlatformDestroyShader(shader);
        mShaderCount--;
    }
}

ERenderSurface *EGraphics::CreateRenderSurface(const ERenderSurfaceDef &def)
{
    ERenderSurface *surface = PlatformCreateRenderSurface();
    if (surface) {
        mRenderSurfaceCount++;
        if (surface->Create(def))
            return surface;
        Destroy(surface);
    }
    return 0;
}

void EGraphics::Destroy(ERenderSurface *surface)
{
    if (surface) {
        mRenderSurfaceCount--;
        PlatformDestroyRenderSurface(surface);
    }
}

// Maps a normal in -1..1 to a texture coordinate in 0..1.
void EGraphics::SetUpNormalMapMatrix()
{
    mEnvironmentMatrix.Scale(EVec3(0.5f, 0.5f, 0.0f));
    mEnvironmentMatrix.PostTranslate(EVec3(0.5f, 0.5f, 1.0f));
}

void EGraphics::DisplayTiming(bool display, const EVec2 &position)
{
    mTimingPosition = position;
    if (display && !mTimingFont) {
        u32 id = EResourceManager::CalcId("systemfont", true);
        if (_fontman.GetSize(id))
            mTimingFont = (ERFont *)_fontman.AddRef(id, 0, 0);
    }
    mDisplayTiming = display;
}

void EGraphics::SetCensorRect(const EVec3 &a, const EVec3 &b, bool flag)
{
    if (mCensorRectCount == 16)
        return;
    mCensorRectUsed[mCensorRectCount] = 1;
    mCensorRectA[mCensorRectCount] = a;
    mCensorRectB[mCensorRectCount] = b;
    mCensorRectFlag[mCensorRectCount] = flag;
    mCensorRectCount++;
}

EVec2 EGraphics::GetFrameBufferTextureCoordinate(EVec2 coordinate)
{
    return coordinate;
}

// The frame rate, the CPU's and the renderer's time as parts of a video frame, and a count, two
// columns in the system font.
void EGraphics::DrawTiming()
{
    if (!mDisplayTiming || !mTimingFont)
        return;
    f32 height = 0.0291666687f;
    ERC *erc = Open((RCMode)0);
    EWindow window;
    window.Select(erc);
    mTimingFont->Select(erc);
    char text[32];
    f32 left = mTimingPosition.x;
    f32 top = mTimingPosition.y;
    EVec2 size = mTimingFont->DoGetStringSize((void *)"XXXX: ", false, true, 0);
    f32 width = size.x;
    EVec2 pos;
    pos.Set(left, top);
    mTimingFont->Draw(erc, "FPS:", pos, (EFontAlignX)0, (EFontAlignY)0, 0, 0, (EFontMatrixType)0, 0, true);
    Sprintf(text, "%d", _fps);
    pos.Set(left + width, top);
    mTimingFont->Draw(erc, text, pos, (EFontAlignX)0, (EFontAlignY)0, 0, 0, (EFontMatrixType)0, 0, true);
    pos.Set(left, top + height);
    mTimingFont->Draw(erc, "CPU:", pos, (EFontAlignX)0, (EFontAlignY)0, 0, 0, (EFontMatrixType)0, 0, true);
    SPRINTF_FLOAT(text, "%.2f", _cputime / _retracetime);
    pos.Set(left + width, top + height);
    mTimingFont->Draw(erc, text, pos, (EFontAlignX)0, (EFontAlignY)0, 0, 0, (EFontMatrixType)0, 0, true);
    pos.Set(left, top + height * 2.0f);
    mTimingFont->Draw(erc, "Ren:", pos, (EFontAlignX)0, (EFontAlignY)0, 0, 0, (EFontMatrixType)0, 0, true);
    SPRINTF_FLOAT(text, "%.2f", _rendertime / _retracetime);
    pos.Set(left + width, top + height * 2.0f);
    mTimingFont->Draw(erc, text, pos, (EFontAlignX)0, (EFontAlignY)0, 0, 0, (EFontMatrixType)0, 0, true);
    pos.Set(left, top + height * 3.0f);
    mTimingFont->Draw(erc, "Vrt:", pos, (EFontAlignX)0, (EFontAlignY)0, 0, 0, (EFontMatrixType)0, 0, true);
    Sprintf(text, "%d", _verticesDrawn);
    pos.Set(left + width, top + height * 3.0f);
    mTimingFont->Draw(erc, text, pos, (EFontAlignX)0, (EFontAlignY)0, 0, 0, (EFontMatrixType)0, 0, true);
    Close(erc);
}
