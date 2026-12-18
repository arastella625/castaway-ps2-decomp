#ifndef GAME_INTERACTOR_INTERACTORVISUALIZER_H
#define GAME_INTERACTOR_INTERACTORVISUALIZER_H

#include "game/EHouse.h"
#include "common/types.h"
#include "common/eastl.h"
#include "game/interactor/compact_map.h"

#include "common/EVec3.h"
#include "engine/graphics/ELights.h"

class ERShader;
class ERModel;
class ERTexture;

// Wii: EOrderTableData, one entry of the house's draw order table. 0x3C bytes: the resource
// set's vector of them is indexed with a divide by 60 (ObjectManipulator::PreDraw).
struct EOrderTableData {
    typedef void (*Callback)(class ELevelDrawData &data, EOrderTableData *entry);

    int field_0x0;       // 0x00
    int field_0x4;       // 0x04  0x2000 at the start
    int field_0x8[3];    // 0x08
    const EVec3 *mPos;   // 0x14
    int field_0x18;      // 0x18
    int field_0x1c;      // 0x1c
    void *mOwner;        // 0x20  EHouse::InsertHouseObject points it into the house. Name ours
    f32 field_0x24;      // 0x24
    Callback mCallback;  // 0x28
    int mPlayer;         // 0x2c
    int field_0x30[3];   // 0x30

    EOrderTableData()
    {
        field_0x0 = 0;
        field_0x4 = 0x2000;
        field_0x8[0] = 0;
        field_0x8[1] = 0;
        field_0x8[2] = 0;
        mPos = 0;
        field_0x18 = 0;
        field_0x1c = 0;
        mOwner = 0;
        field_0x24 = 1.0f;
        mCallback = 0;
        mPlayer = 0;
        field_0x30[0] = 0;
        field_0x30[1] = 0;
        field_0x30[2] = 0;
    }
};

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

    ~InteractorResourceSet(); // 0x150E60
    bool AddModel(u32 id); // 0x1510C8
    ERModel *GetModel(u32 id); // 0x1513B0  Wii's name: the same as GetShader, for models
    bool AddShader(u32 id); // 0x151660
    ERShader *GetShader(u32 id); // 0x151AE8
    bool RemoveShader(u32 id); // 0x151968  Wii's name, from WallManipulator::OnStop
    void ClearSet(); // 0x151DB8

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
    void CreateResources(WallPainter &p);           // 0x1559B0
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

    void Draw(class PlacementObject &p, EVec3 &pos); // 0x1594F0
    // Wii's name. The colour, then the matrix.
    void DrawResource(Interactor &i, int id, const EVec3 &color, struct EMat4 *mat); // 0x159928

    static class ERC *s_pERC;       // 0x491FE8
    static f32 s_gridDrawOffset[];  // 0x491FF0  one height per lot
};

}

#endif
