#ifndef ENGINE_GRAPHICS_EGRAPHICS_H
#define ENGINE_GRAPHICS_EGRAPHICS_H

#include "common/types.h"

class ETexture;
class EDL;
class ERC;
class ETextureDef;
class ERenderSurface;
template <class T> struct TRect;
class ERenderSurfaceDef;
class EMovie;
class EShader;
class EShaderDef;
struct EVec3;

// Wii: EGraphics, the platform graphics device; _pGfx points at the one instance. Only the
// virtual order is placed, from the Wii vtable (__vt__9EGraphics). ERTexture proves two slots on
// PS2: Refresh calls slot 7 (Flush, +0x40) and Deallocate slot 25 (Destroy(ETexture*), +0xD0),
// the same indices as the Wii. The slots between keep their Wii names with simplified arguments.
class EGraphics {
public:
    virtual ~EGraphics();
    virtual void ManagedStartup();
    virtual void ManagedShutdown();
    virtual void Init();
    virtual void Shutdown();
    virtual void BeginFrame();
    virtual void EndFrame();
    virtual void Flush();                         // slot 7
    // Wii's arguments: GameData::SetBlackGraphicsBackgroundColor passes (EVec3(0), 0xFF, true).
    virtual void SetBackgroundColor(const EVec3 &color, int alpha, bool a); // slot 8
    virtual void GetBackgroundColor();
    virtual void GetShadowMapTexture();
    virtual void GetShadowMapRenderSurface();
    virtual void FrameBufferClearFlag();
    virtual void FrameBufferClearRequestFlag();
    // Wii: GetOutputRect__9EGraphicsFR8TRect<f>i; EWindow::SetRenderSurface passes its
    // surface index through.
    virtual void GetOutputRect(TRect<f32> &rect, int index); // slot 14
    virtual void GetScissorRect();
    virtual void DrawCensorRects(ERC *rc);
    virtual void Open();
    virtual void Close(ERC *rc);
    virtual void GetFrameBufferTexture(int index);
    virtual void GetDepthBufferTexture();
    virtual void Execute(EDL *dl, bool wait);
    virtual void Destroy(EDL *dl);
    virtual bool NeedFlushToDestroy(EDL *dl);
    virtual ETexture *CreateTexture(const ETextureDef &def);
    virtual void Destroy(ETexture *texture);      // slot 25
    // Slots 26 to 35 from the Wii vtable; CRDTarget::EndCredits calls 28 (+0xE8) and 35 (+0x120).
    virtual bool NeedFlushToDestroy(ETexture *texture);
    virtual ERenderSurface *CreateRenderSurface(const ERenderSurfaceDef &def);
    virtual void Destroy(ERenderSurface *surface); // slot 28
    virtual bool NeedFlushToDestroy(ERenderSurface *surface);
    virtual EMovie *CreateMovie();
    virtual void Destroy(EMovie *movie);
    virtual bool NeedFlushToDestroy(EMovie *movie);
    virtual u32 GetLargestAvailableTextureMemoryBlock();
    virtual EShader *CreateShader(EShaderDef &def);
    virtual void Destroy(EShader *shader);         // slot 35
};

extern EGraphics *_pGfx; // 0x4A0728

#endif
