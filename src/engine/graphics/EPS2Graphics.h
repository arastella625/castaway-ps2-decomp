#ifndef ENGINE_GRAPHICS_EPS2GRAPHICS_H
#define ENGINE_GRAPHICS_EPS2GRAPHICS_H

#pragma interface

#include "engine/graphics/EGraphics.h"

// The PS2's graphics device, the object at 0x594FD0 that _pGfx points at. Our name, after EPS2Engine;
// the Wii's counterpart is ENgcGraphics. Only EGraphics's pure slots are declared, so that the object
// can be.
class EPS2Graphics : public EGraphics {
public:
    virtual void PureSlot48();
    virtual ETexture *PlatformCreateTexture();
    virtual void PlatformDestroyTexture(ETexture *texture);
    virtual EShader *PlatformCreateShader();
    virtual void PlatformDestroyShader(EShader *shader);
    virtual ERenderSurface *PlatformCreateRenderSurface();
    virtual void PlatformDestroyRenderSurface(ERenderSurface *surface);
    virtual EMovie *PlatformCreateMovie();
    virtual void PlatformDestroyMovie(EMovie *movie);
};

#endif
