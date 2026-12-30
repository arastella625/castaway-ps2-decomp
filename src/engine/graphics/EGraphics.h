#ifndef ENGINE_GRAPHICS_EGRAPHICS_H
#define ENGINE_GRAPHICS_EGRAPHICS_H

#pragma interface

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
class ERFont;
class EViewport;

// Wii: EGraphics, the platform graphics device; _pGfx points at the one instance. The vtable at
// 0x500A00 is the abstract base's: the platform class fills the pure slots. The order is the
// Wii's (__vt__9EGraphics), and the PS2 table has the same pure slots in the same places.
// ERTexture proves two slots on PS2: Refresh calls Flush (+0x40) and Deallocate
// Destroy(ETexture*) (+0xD0). The slots still declared void are not matched yet.
class EGraphics : public EGlobalManagerClient {
public:
    // Stored with sw, so words on PS2 (the Wii has bytes). Our names.
    int mInFrame;     // 0x04  set by BeginFrame, cleared by EndFrame
    int mInitialized; // 0x08  set by Init
    u32 mFrameBufferClearFlag;        // 0x0C
    u32 mFrameBufferClearRequestFlag; // 0x10  SetBackgroundColor's flag argument
    int mDisplayTiming; // 0x14  DisplayTiming's argument, stored as a word
    int mActualScreenXSize; // 0x18
    int mActualScreenYSize; // 0x1C
    int mScreenXOffset;       // 0x20
    int mScreenYOffset;       // 0x24
    int field_0x28; // 0x28  -1 from the constructor
    int field_0x2c; // 0x2C  -1 from the constructor
    // How many of each exist: the Create and Destroy functions count them. Our names.
    int mRenderSurfaceCount; // 0x30
    int mTextureCount;       // 0x34
    int mShaderCount;        // 0x38
    int field_0x3c;          // 0x3C
    EMat4 mEnvironmentMatrix; // 0x40  ERC::EnvironmentMap's texture matrix
    EVec3 mBackgroundColor; // 0x80
    int mBackgroundAlpha;   // 0x8C
    ERFont *mTimingFont;   // 0x90  "systemfont"; Wii: LoadSystemFont, inlined into DisplayTiming
    u32 field_0x94;        // 0x94
    u32 field_0x98;        // 0x98
    EVec2 mTimingPosition; // 0x9C  DisplayTiming's position
    // Wii: SetCensorRect adds one entry to these arrays, up to 16. PS2 keeps the flags as words.
    // The field names are ours; the PS2 DrawCensorRects is empty.
    int mCensorRectUsed[16];  // 0xA4  1 for each rect added
    EVec3 mCensorRectA[16];   // 0xE4  SetCensorRect's first vector
    EVec3 mCensorRectB[16];   // 0x1A4 its second
    int mCensorRectFlag[16];  // 0x264 its bool
    int mCensorRectCount;     // 0x2A4
    u32 field_0x2a8;          // 0x2A8
    u32 field_0x2ac;          // 0x2AC
    f32 mScreenAspect; // 0x2B0
    ERC *mOpenRC;      // 0x2B4  the RC Open made with mode 0; Flush sends it. Our name.

    EGraphics(); // 0x3F5FC0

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
    // Returns the display list of a mode 1 RC; a mode 0 one is executed and 0 returned.
    virtual EDL *Close(ERC *rc);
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
    virtual EVec2 GetFrameBufferTextureCoordinate(EVec2 coordinate);
    virtual void ProcessFrameEffects();
    virtual void DoSetupFrameBuffer(int buffer);
    virtual void SelectFrameBuffer(int buffer);
    virtual EDL *AllocDL(RCMode mode);
    virtual void FreeDL(EDL *dl, RCMode mode);
    virtual ERC *AllocRC(RCMode mode);
    virtual void FreeRC(ERC *rc, RCMode mode);
    // The Create and Destroy functions call these six in this order; the names are ours.
    virtual ETexture *PlatformCreateTexture() = 0;
    virtual void PlatformDestroyTexture(ETexture *texture) = 0;
    virtual EShader *PlatformCreateShader() = 0;
    virtual void PlatformDestroyShader(EShader *shader) = 0;
    virtual ERenderSurface *PlatformCreateRenderSurface() = 0;
    virtual void PlatformDestroyRenderSurface(ERenderSurface *surface) = 0;
    // CreateMovie and Destroy(EMovie*) only forward to these two.
    virtual EMovie *PlatformCreateMovie() = 0;
    virtual void PlatformDestroyMovie(EMovie *movie) = 0;
    virtual void SetUpNormalMapMatrix();

    void DrawTiming(); // 0x3F62F0
    void ComputeViewport(EViewport &viewport, const TRect<f32> &rect); // 0x3F6210
    EDL *AllocateDL(RCMode mode); // 0x405ED0  calls AllocDL; our name, after the Wii's DeallocateDL
    void DeallocateDL(EDL *dl, RCMode mode); // 0x405F18
    void DisplayTiming(bool display, const EVec2 &position); // 0x406318
    void SetCensorRect(const EVec3 &a, const EVec3 &b, bool flag); // 0x4063C0
};

extern EGraphics *_pGfx; // 0x4A0728

#endif
