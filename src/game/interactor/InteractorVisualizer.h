#ifndef GAME_INTERACTOR_INTERACTORVISUALIZER_H
#define GAME_INTERACTOR_INTERACTORVISUALIZER_H

#include "game/EHouse.h"
#include "game/level/EOrderTableData.h"
#include "common/types.h"
#include "common/eastl.h"
#include "game/interactor/compact_map.h"

#include "common/EVec3.h"
#include "engine/graphics/ELights.h"

class ERShader;
class ERModel;
class ERTexture;

// EOrderTableData moved to game/level/EOrderTableData.h (EHouse holds one).

class ERC;

namespace InteractorModule {

class Interactor;
class DirectInteractor;
class FloorPainter;
class ObjectManipulator;
class RayInteractor;
class SimInteractor;
class WallManipulator;
class WallPainter;

// Wii: InteractorResourceSet, the models, shaders and textures the visualizer keeps for one
// interactor, each looked up by resource ID, with the IDs it holds references on in the
// order they were added (Wii ClearSet releases each list through its manager).
class InteractorResourceSet {
public:
    typedef simstd::compact_map<u32, ERModel *, eastl::less<u32>, eastl::allocator> ModelMap;
    typedef simstd::compact_map<u32, ERShader *, eastl::less<u32>, eastl::allocator> ShaderMap;
    typedef simstd::compact_map<u32, ERTexture *, eastl::less<u32>, eastl::allocator> TextureMap;

    ModelMap mModels;       // 0x00
    ShaderMap mShaders;     // 0x14
    TextureMap mTextures;   // 0x28
    eastl::vector<u32, eastl::allocator> mModelIDs;                  // 0x3c
    eastl::vector<u32, eastl::allocator> mShaderIDs;                 // 0x4c
    eastl::vector<u32, eastl::allocator> mTextureIDs;                // 0x5c
    eastl::vector<EOrderTableData, eastl::allocator> mOrderTable; // 0x6c

    InteractorResourceSet();  // 0x150DD8
    InteractorResourceSet(const InteractorResourceSet &other); // 0x1758F0
    ~InteractorResourceSet(); // 0x150E60
    bool AddModel(u32 id); // 0x1510C8
    ERModel *GetModel(u32 id); // 0x1513B0  Wii's name: the same as GetShader, for models
    bool AddShader(u32 id); // 0x151660
    ERShader *GetShader(u32 id); // 0x151AE8
    bool RemoveShader(u32 id); // 0x151968  Wii's name, from WallManipulator::OnStop
    void ClearSet(); // 0x151DB8

    // Wii's name, inlined on PS2 (CreateResources): a copy at the end, whose first word is then
    // its index's.
    void AddOrderTableData(const EOrderTableData &data)
    {
        mOrderTable.push_back(data);
        mOrderTable.back().mNext = 0;
    }
    // Wii: GetOrderTableData(index), inlined on PS2 (ObjectManipulator::PreDraw).
    EOrderTableData *GetOrderTableData(u32 index)
    {
        if (index < mOrderTable.size())
            return &mOrderTable[index];
        return 0;
    }
};

typedef simstd::compact_map<Interactor *, InteractorResourceSet, eastl::less<Interactor *>, eastl::allocator>
    InteractorResourceMap;

// Wii: InteractorVisualizer, which draws every interactor's cursor and previews. The
// interactors' PreDraw and Draw pass themselves to the overload for their class.
class InteractorVisualizer {
public:
    // Wii: one draw-table entry per player at the start; PreDraw fills the player's.
    EOrderTableData *mOrderData[2]; // 0x00
    // One set per interactor, sorted by the interactor's address.
    InteractorResourceMap mSets; // 0x08
    ELights mLights; // 0x1c

    bool SelectShader(Interactor &i, int id); // 0x178A58
    void SetDefaultLights(); // 0x178AE0

    InteractorVisualizer(); // 0x154628
    ~InteractorVisualizer(); // 0x1786B0
    void Initialize();       // 0x1546B0
    void Shutdown();         // 0x178750
    static void InteractorOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry); // 0x159410
    void SetupDrawCallback(EHouse *house, int player); // 0x1789A8
    void DrawBPVisuals(class ERC *rc, Interactor &i);  // 0x178828
    void DrawBPGrid(class ERC *rc, Interactor &i);     // 0x158DE0
    void DrawBPWallCaps(class ERC *rc, Interactor &i); // 0x158538

    InteractorResourceSet *CreateResourceSet(Interactor &i);          // 0x159B48
    InteractorResourceSet *GetInteractorResourceSet(Interactor *i);   // 0x15A078
    int CreateResources(ObjectManipulator &m);      // 0x158380
    void CreateResources(WallManipulator &m);       // 0x156258
    void CreateResources(FloorPainter &p);          // 0x1547A0
    int CreateResources(WallPainter &p);            // 0x1559B0
    // Wii: CreateResources(SimInteractor &), inlined into SimInteractor::OnCreate.
    int CreateResources(SimInteractor &s);
    int CreateResources(RayInteractor &r);          // the same, into RayInteractor::OnCreate
    // Both ObjectManipulator::OnDestroy and SimInteractor::OnDestroy call this one address,
    // so it takes the base: Wii's DestroyResourceSet(Interactor &).
    bool DestroyResourceSet(Interactor &i);         // 0x159ED0
    void DestroyResources(FloorPainter &p);         // 0x178788
    int CreateResources(DirectInteractor &d);       // 0x178898
    int DestroyResources(DirectInteractor &d);      // 0x1788A0
    void PreDraw(DirectInteractor &d);              // 0x1788A8
    void Draw(DirectInteractor &d);                 // 0x178908
    void PreDraw(FloorPainter &p);                  // 0x1787A8
    void Draw(FloorPainter &p);                     // 0x1549B0
    void Draw(WallPainter &p);                      // 0x155B68
    void Draw(WallManipulator &m);                  // 0x156D90
    void Draw(ObjectManipulator &m);                // 0x159158
    void Draw(SimInteractor &s);                    // 0x159270

    // Wii's names.
    void DrawWallpaperRoomPreview(WallPainter &p);            // 0x155E58
    int DrawWallpaperPreviewOnAffectedWalls(WallPainter &p); // 0x156030
    int DrawWallpaperRectPreview(ERShader *shader, const struct EVec2 &from, const struct EVec2 &to,
                                  f32 height); // 0x1564B8
    void DrawFloorRoomPreview(ERC *rc, const EVec3 &pos);     // 0x1553E0
    void DrawFloorRectPreview(ERC *rc, const EVec3 &from, const EVec3 &to); // 0x1550D0
    void DrawWallCapQuad(ERShader *shader, struct EVec2 &from, struct EVec2 &to, struct EVec2 &offset,
                         f32 height); // 0x158AF8
    void DrawWallRectPreview(WallManipulator &m);             // 0x1570B0
    void DrawVerticalRect(ERShader *shader, const struct EVec2 &from, const struct EVec2 &to, f32 height,
                          int texGenMode, f32 alpha); // 0x1572B8
    void DrawRoomPreview(WallManipulator &m);                 // 0x1576F8
    int DrawPreviewOnAffectedWalls(WallManipulator &m, EVec3 from, EVec3 to); // 0x157960

    void Draw(class PlacementObject &p, EVec3 &pos); // 0x1594F0
    // Wii's name. The colour, then the matrix.
    void DrawResource(Interactor &i, int id, const EVec3 &color, struct EMat4 *mat); // 0x159928

    static class ERC *s_pERC;       // 0x491FE8
    static f32 s_gridDrawOffset[];  // 0x491FF0  one height per lot
};

}

#endif
