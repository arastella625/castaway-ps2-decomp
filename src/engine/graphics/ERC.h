#ifndef ENGINE_GRAPHICS_ERC_H
#define ENGINE_GRAPHICS_ERC_H

#pragma interface

#include "common/types.h"
#include "common/EVec2.h"
#include "common/EVec4.h"

class ETexture;

// Wii: RCMode, what EGraphics::Open, AllocDL and AllocRC are asked for. DeselectTextures opens
// mode 0; the names of the values are unknown.
enum RCMode {};

class ELights;
struct EMat4;

// Wii: ERC, the render context every Draw takes. The vptr is at +0x60. The slots are the
// Wii's, in its order, up to the one the decompiled code calls; the ones before it have no
// parameters here, and the Wii's overloads of one name got a letter.
class ERC {
public:
    u8 pad_0x0[0x60];

    ERC(); // 0x4067B8

    virtual ~ERC();
    virtual void Send();
    virtual void TriStrip();
    virtual void TriStripB();
    virtual void TriStripRef();
    virtual void TriStripC();
    virtual void TriStripRefB();
    virtual void TriIndexed();
    virtual void DrawBox();
    virtual void Vertex();
    virtual void TriFan();
    virtual void TriList();
    virtual void QuadList();
    virtual void QuadListB();
    virtual void LineList();
    virtual void LineStrip();
    virtual void PointList();
    virtual void PointListB();
    virtual void SpriteList();
    virtual void ParticleList();
    virtual void ParticleListRot();
    virtual void LineStreakList();
    virtual void SpriteListB();
    virtual void DisplayList();
    virtual void Viewport();
    virtual void ClipRect();
    virtual void Scissor();
    virtual void ModelMatrixList(const EMat4 *matrices, int count);
    virtual void ModelMatrixIndex();
    virtual void ModelMatrices();
    virtual void ModelMatrixId();
    virtual void ViewMatrix();
    virtual void ProjectionMatrix();
    virtual void WindowMatrix();
    virtual void EnvironmentMap();
    virtual void TextureMatrix();
    // Wii: Texture__3ERCFP8ETexturei. EGraphics::DeselectTextures clears stages 0 and 1.
    virtual void Texture(ETexture *texture, int stage);
    virtual void EnableGeometryModes();
    virtual void DisableGeometryModes();
    virtual void SetGeometryModes();
    virtual void EnableRasterModes();
    virtual void DisableRasterModes();
    virtual void SetRasterModes();
    virtual void SaveState();
    virtual void RestoreState();
    virtual void Lights(const ELights &lights);
    virtual void LightsRadiosity();
    virtual void Material();
    virtual void VertexMorphWeightsList();
    virtual void Callback();
    virtual void Rect(const EVec2 &pos, const EVec2 &size, const EVec2 &a, const EVec2 &b,
                      const EVec4 &color, f32 c);
    virtual void RectB();
    virtual void RectList();
    virtual void RectListRot();
    virtual void DirectRect();
    virtual void MipMapSetup();
    virtual void SetMipMap();
    virtual void RecalcMatrices();
    virtual void ZTest();
    virtual void AlphaTest();
    virtual void Stencil();
    virtual void RenderSurface();
    virtual void ProcessFrameEffects();
    virtual void Debug();
    virtual void SaveImageData();
    virtual void SetCombineMode();
    virtual void SetColorModulation();
    virtual void EnableColorModulation();
    virtual void SetBlendMode();
    virtual void SetBlendModePass3();
    virtual void SetTextureAlphaValue();
    virtual void Noop();
    virtual void ZClear();
    virtual void StencilClear();
    virtual void SetDebugMarker();
    virtual void MovieFrame();
    virtual void SetAlpha(f32 alpha);
};

// Wii: _BLACK, the colour.
extern EVec4 _BLACK; // 0x515240

#endif
