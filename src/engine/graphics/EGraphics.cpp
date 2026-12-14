#include "engine/graphics/EGraphics.h"
#include "engine/graphics/EDL.h"
#include "engine/graphics/ERShader.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "game/level/EResourceManager.h"

// The base's inline destructor is all there is: the copy stores EGlobalManagerClient's vtable
// and calls EGlobalManager::ShutdownIfIncomplete.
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
