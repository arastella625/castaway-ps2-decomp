#ifndef ENGINE_GRAPHICS_EGRAPHICS_H
#define ENGINE_GRAPHICS_EGRAPHICS_H

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "common/TRect.h"
#include "base/core/EGlobalManager.h"
#include "engine/graphics/ERC.h"

class ETexture;
class EDL;
class ETextureDef;
class ERenderSurface;
class ERenderSurfaceDef;
class EMovie;
class EShader;
class EShaderDef;

// Wii: EGraphics, the platform graphics device; _pGfx points at the one instance. The vtable at
// 0x500A00 is the abstract base's: the platform class fills the pure slots. The order is the
// Wii's (__vt__9EGraphics), and the PS2 table has the same pure slots in the same places.
// ERTexture proves two slots on PS2: Refresh calls Flush (+0x40) and Deallocate
// Destroy(ETexture*) (+0xD0). The slots still declared void are not matched yet.
class EGraphics : public EGlobalManagerClient {
public:
    u8 pad_0x4[0x8];
    u32 mFrameBufferClearFlag;        // 0x0C
    u32 mFrameBufferClearRequestFlag; // 0x10  SetBackgroundColor's flag argument
    u8 pad_0x14[0x4];
    int mActualScreenXSize; // 0x18
    int mActualScreenYSize; // 0x1C
    int mScreenXOffset;       // 0x20
    int mScreenYOffset;       // 0x24
    u8 pad_0x28[0x18];
    EMat4 mEnvironmentMatrix; // 0x40  ERC::EnvironmentMap's texture matrix
    EVec3 mBackgroundColor; // 0x80
    int mBackgroundAlpha;   // 0x8C
    u8 pad_0x90[0x220];
    f32 mScreenAspect; // 0x2B0

    // Wii's names; inlined on PS2 (EGlobal::UseOptionsScreenAdjustXY).
    void SetScreenXOffset(int offset) { mScreenXOffset = offset; }
    void SetScreenYOffset(int offset) { mScreenYOffset = offset; }

    virtual ~EGraphics();
    virtual bool ManagedStartup();
    virtual void ManagedShutdown();
    virtual bool Init(); // EEngine::InitSubsystems stops when it fails
    virtual void Shutdown();
    virtual void BeginFrame();
    virtual void EndFrame();
    virtual void Flush();
    // Wii's arguments: GameData::SetBlackGraphicsBackgroundColor passes (EVec3(0), 0xFF, true).
    virtual void SetBackgroundColor(const EVec3 &color, int alpha, bool clear);
    virtual void GetBackgroundColor(EVec3 &color, int &alpha);
    virtual ETexture *GetShadowMapTexture();
    virtual ERenderSurface *GetShadowMapRenderSurface();
    virtual u32 FrameBufferClearFlag();
    virtual u32 FrameBufferClearRequestFlag();
    // EWindow::SetRenderSurface passes its surface index through.
    virtual void GetOutputRect(TRect<f32> &rect, int index);
    virtual void GetScissorRect(TRect<f32> *out, TRect<f32> &rect, TRect<f32> &viewport);
    virtual void DrawCensorRects(ERC *rc);
    virtual ERC *Open(RCMode mode);
    // Returns a value on both builds (0 when rc is null); its type is a guess.
    virtual int Close(ERC *rc);
    virtual ETexture *GetFrameBufferTexture(int index);
    virtual ETexture *GetDepthBufferTexture();
    virtual void Execute(EDL *dl, bool wait);
    virtual void Destroy(EDL *dl);
    virtual bool NeedFlushToDestroy(EDL *dl);
    virtual ETexture *CreateTexture(const ETextureDef &def);
    virtual void Destroy(ETexture *texture);
    // CRDTarget::EndCredits calls Destroy(ERenderSurface*) (+0xE8) and Destroy(EShader*) (+0x120).
    virtual bool NeedFlushToDestroy(ETexture *texture);
    virtual ERenderSurface *CreateRenderSurface(const ERenderSurfaceDef &def);
    virtual void Destroy(ERenderSurface *surface);
    virtual bool NeedFlushToDestroy(ERenderSurface *surface);
    virtual EMovie *CreateMovie();
    virtual void Destroy(EMovie *movie);
    virtual bool NeedFlushToDestroy(EMovie *movie);
    virtual int GetLargestAvailableTextureMemoryBlock(); // -1: no limit known
    virtual EShader *CreateShader(EShaderDef &def);
    virtual void Destroy(EShader *shader);
    virtual bool NeedFlushToDestroy(EShader *shader);
    // Wii: unsigned long, 32-bit there; PS2 passes the size without the 64-bit truncation.
    virtual void *AllocVertexData(u32 size);
    virtual void FreeVertexData(void *data);
    virtual f32 GetFarZVal();
    virtual f32 GetNearZVal();
    virtual f32 GetScreenAspect();
    virtual f32 SetScreenAspect(f32 aspect);
    virtual int GetActualScreenXSize();
    virtual int GetActualScreenYSize();
    virtual int GetMaxTextureXSize();
    virtual int GetMaxTextureYSize();
    // Pure on both builds, so the Wii gives no name. The names of all the pure slots are ours.
    virtual void PureSlot48() = 0;
    virtual void GrabFrameBufferChunk32(int x, int y, int width, int height, u32 *pixels,
                                        int *size);
    virtual void DeselectTextures();
    virtual void DiscardAllVram();
    virtual void ClearStencilBuffer();
    virtual void DoSwapBuffer(int buffer);
    virtual void GetFrameBufferTextureCoordinate(EVec2 coordinate);
    virtual void ProcessFrameEffects();
    virtual void DoSetupFrameBuffer(int buffer);
    virtual void SelectFrameBuffer(int buffer);
    virtual EDL *AllocDL(RCMode mode);
    virtual void FreeDL(EDL *dl, RCMode mode);
    virtual ERC *AllocRC(RCMode mode);
    virtual void FreeRC(ERC *rc, RCMode mode);
    virtual void PureSlot62() = 0;
    virtual void PureSlot63() = 0;
    virtual void PureSlot64() = 0;
    virtual void PureSlot65() = 0;
    virtual void PureSlot66() = 0;
    virtual void PureSlot67() = 0;
    // CreateMovie and Destroy(EMovie*) only forward to these two.
    virtual EMovie *PlatformCreateMovie() = 0;
    virtual void PlatformDestroyMovie(EMovie *movie) = 0;
    virtual void SetUpNormalMapMatrix();

    void DrawTiming(); // 0x3F62F0
};

extern EGraphics *_pGfx; // 0x4A0728

#endif
