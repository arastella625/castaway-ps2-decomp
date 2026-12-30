#ifndef ENGINE_GRAPHICS_ERC_H
#define ENGINE_GRAPHICS_ERC_H

#pragma interface

#include "common/types.h"
#include "common/EString.h"
#include "common/EVec2.h"
#include "common/EVec4.h"
#include "common/TRect.h"

class EDL;
class ELights;
class EMaterial;
class EMovie;
class ERenderSurface;
class ETexture;
class EViewport;
struct EDLEntry;
struct EGELineStreak;
struct EGEPackedParticle;
struct EGEParticleListInfo;
struct EGEVert; // 0x50 bytes; nothing here looks inside

// Wii: RCMode, what EGraphics::Open, AllocDL and AllocRC are asked for. DeselectTextures opens
// mode 0; Terminate packs a mode 1 list into one block. The names of the values are unknown.
enum RCMode {};

// Wii: ETCTransformSource. EnvironmentMap passes 1, or 4 for its second argument.
enum ETCTransformSource {};

// Wii: ERC, the render context every Draw takes. It draws nothing: each method records an entry
// in a display list (EDL.h) that the platform's renderer runs later. The vtable is 0x500C68, in
// the Wii's order. The Wii overrides most of it in ENgcRC, whose hardware draws at once, so the
// name list calls these bodies ENgcRC's; on PS2 they are the base class's own. Parameter names
// without a meaning are ours.
class ERC {
public:
    EDL *mDL;               // 0x00  what it records into
    int mEntriesLeft;       // 0x04  in the current block
    EDLEntry *mNextEntry;   // 0x08
    RCMode mMode;           // 0x0C
    bool mTerminated;       // 0x10
    bool mHasCommands;      // 0x14
    u8 mOpenCommands;       // 0x18
    int mPrimitive;         // 0x1C  BeginCommand's last: 2 draws, 1 loads matrices, 0 the rest
    int mNumBlocks;         // 0x20
    int mMatrixIds[4];      // 0x24  which model matrix each slot uses, 0xFF for none
    bool mMatrixIdsChanged; // 0x34
    void *mMatrices;        // 0x38
    int mNumMatrices;       // 0x3C
    bool mMatricesChanged;  // 0x40
    int mMaxMatrixIndex;    // 0x44
    u8 pad_0x48[0xC];
    int field_0x54;
    int field_0x58;
    EString mName; // 0x5C
    // vptr           0x60

    ERC(); // 0x4067B8

    virtual ~ERC(); // 0x406838
    virtual void Send(); // 0x3F6FE0: hands the commands so far to the device and starts again
    virtual void TriStrip(const EGEVert *verts, int count);
    virtual void TriStrip(int count, const f32 *positions, const f32 *uvs, const u8 *colors,
                          const s8 *normals, const u8 *matrixIds, s16 **unused, bool twoUvs);
    virtual void TriStripRef(int count, const f32 *positions, const f32 *uvs, const u8 *colors,
                             const s8 *normals, const u8 *matrixIds, s16 **unused, bool twoUvs);
    virtual void TriStrip(int count, const s16 *positions, const s16 *uvs, const u8 *colors,
                          const s8 *normals, const u8 *matrixIds, s16 **unused, bool twoUvs);
    virtual void TriStripRef(int count, const s16 *positions, const s16 *uvs, const u8 *colors,
                             const s8 *normals, const u8 *matrixIds, s16 **unused, bool twoUvs);
    virtual void TriIndexed(int count, const u8 *indices);
    virtual void DrawBox(const EVec3 &min, const EVec3 &max);
    virtual void Vertex(int count, int id, const f32 *positions, const f32 *uvs, const u8 *colors,
                        const s8 *normals, const u8 *matrixIds);
    virtual void TriFan(const EGEVert *verts, int count);
    virtual void TriList(const EGEVert *verts, int count);
    virtual void QuadList(const EGEVert *verts, int count);
    virtual void QuadList(int count, const f32 *positions, const f32 *uvs, const u8 *colors,
                          const s8 *normals, const s8 *const *unused, bool twoUvs);
    virtual void LineList(const EGEVert *verts, int count);
    virtual void LineStrip(const EGEVert *verts, int count);
    virtual void PointList(const EGEVert *verts, int count);
    virtual void PointList(int count, const f32 *positions, const f32 *uvs, const u8 *colors,
                           const s8 *normals, const u8 *matrixIds);
    virtual void SpriteList(const EGEVert *verts, int count);
    virtual void ParticleList(int count, const EGEPackedParticle *particles);
    virtual void ParticleListRot(int count, const EGEPackedParticle *particles);
    virtual void LineStreakList(int count, const EVec4 &a, const EVec4 &b, EGELineStreak *streaks);
    virtual void SpriteList(int count, const f32 *positions, const f32 *uvs, const u8 *colors,
                            const s8 *normals, const u8 *matrixIds);
    virtual void DisplayList(EDL *dl);
    virtual void Viewport(EViewport *viewport);
    virtual void ClipRect(const TRect<f32> &rect);
    virtual void Scissor(TRect<f32> *rect);
    virtual void ModelMatrixList(const EMat4 *matrices, int count);
    virtual void ModelMatrixIndex(int slot, int index);
    virtual void ModelMatrices(const EMat4 *matrices, int count);
    virtual void ModelMatrixId();
    virtual void ViewMatrix(const EMat4 *matrix, int index, f32 unused);
    virtual void ProjectionMatrix(const EMat4 *matrix);
    virtual void WindowMatrix(const EMat4 *matrix);
    virtual void EnvironmentMap(bool enable, bool normals, int stage);
    virtual void TextureMatrix(const EMat4 *matrix, ETCTransformSource source, bool a, bool b,
                               int stage);
    virtual void Texture(ETexture *texture, int stage); // EGraphics::DeselectTextures clears 0 and 1
    virtual void EnableGeometryModes(u32 modes);
    virtual void DisableGeometryModes(u32 modes);
    virtual void SetGeometryModes(u32 modes);
    virtual void EnableRasterModes(u32 modes, int stage);
    virtual void DisableRasterModes(u32 modes, int stage);
    virtual void SetRasterModes(u32 modes, int stage);
    virtual void SaveState();
    virtual void RestoreState();
    virtual void Lights(ELights *lights);
    virtual void LightsRadiosity(const EVec3 &a, const EVec3 &b, f32 c);
    virtual void Material(EMaterial *material);
    virtual void VertexMorphWeightsList(f32 *weights);
    virtual void Callback(void (*function)(u32, u16, u8), u32 a, u16 b, u8 c);
    virtual void Rect(const EVec2 &pos, const EVec2 &size, const EVec2 &a, const EVec2 &b,
                      const EVec4 &color, f32 c);
    virtual void Rect(const EVec2 &pos, const EVec2 &size, const EVec4 *color, const EVec2 &a,
                      const EVec2 &b, f32 c);
    virtual void RectList(int count, f32 *rects, const EVec4 &color, f32 c);
    virtual void RectListRot(int count, f32 *rects, const EVec4 &color, f32 c);
    virtual void DirectRect(const EVec2 &pos, const EVec2 &size, const EVec4 &color, f32 c);
    virtual void MipMapSetup(const EGEVert *verts, int count, bool a, bool b);
    virtual void SetMipMap(f32 bias, int stage);
    virtual void RecalcMatrices(int a, int b);
    virtual void ZTest(bool enable, int write, int a, int function);
    virtual void AlphaTest(bool enable, int function, f32 reference, int stage);
    virtual void Stencil(int a, int b, int c);
    virtual void RenderSurface(ERenderSurface *surface, int index);
    virtual void ProcessFrameEffects(int a, void *data);
    virtual void Debug(u32 a, u32 b);
    virtual void SaveImageData(ERenderSurface *surface);
    virtual void SetCombineMode(int mode, int stage);
    virtual void SetColorModulation(int a, EVec4 color);
    virtual void EnableColorModulation(bool enable);
    virtual void SetBlendMode(int a, int b, int c, int d, f32 fixedAlpha, int stage);
    virtual void SetBlendModePass3(int a, int b, int c, int d, int e);
    virtual void SetTextureAlphaValue(u8 a, u8 b, u8 c);
    virtual void Noop();
    virtual void ZClear(f32 left, f32 top, f32 right, f32 bottom, f32 z);
    virtual void StencilClear(f32 left, f32 top, f32 right, f32 bottom, int value);
    virtual void SetDebugMarker(int marker);
    virtual void MovieFrame(EMovie *movie);
    virtual void SetAlpha(f32 alpha);
    virtual void SetFogValues(f32 a, const EVec4 &color);
    virtual void CopyScreenToTexture(ETexture *texture, const EVec4 &rect, const EVec2 &pos);
    virtual void SetAlphaPlane(f32 a, EVec4 plane, f32 b, f32 c);
    virtual void *AllocVertexData(u32 size);
    virtual void ParticleListInfo(EGEParticleListInfo *info);
    virtual int ParticleListBegin(u32 a, u32 b);
    virtual void ParticleListEnd(u32 a);
    virtual void SetVertexMorphingOnOrOff(bool on);
    virtual void Init(RCMode mode); // 0x406890
    virtual void Terminate(); // 0x3F71A8: writes the last entry
    virtual EDLEntry *NewEntry(int words); // 0x4069F0: room for that many 8-byte entries
    virtual void BeginCommand(int primitive, int type); // 0x406948
    virtual void EndCommand(); // 0x402BF8
    virtual void GeometrySetup(); // 0x408BB8
    virtual void FlushQueuedMatrices(); // 0x407A08

    void ResetMatrixIds()
    {
        for (int i = 0; i < 4; i++)
            mMatrixIds[i] = 0xFF;
    }
    void AddTextureReference(ETexture *texture);
    void AddDisplayListReference(EDL *dl);

    static void Connect(EDLEntry *from, EDLEntry *to);  // 0x406AA8
    void *Alloc(u32 size, int alignment);               // 0x4094E8
    EDLEntry *AllocFlushable(u32 size, int alignment);  // 0x409510
    void AllocFlushableExternal(void *block, int size); // 0x409530
    void *AllocAndCopy(const void *data, int size);     // 0x409550
};
STATIC_ASSERT(ERC_size, sizeof(ERC) == 0x64);

// Wii: _BLACK, the colour.
extern EVec4 _BLACK; // 0x515240
// Wii's names: the whole of a texture, (0, 0) to (1, 1).
extern const EVec2 _defULTextureCoord; // 0x515200
extern const EVec2 _defLRTextureCoord; // 0x515208

#endif
