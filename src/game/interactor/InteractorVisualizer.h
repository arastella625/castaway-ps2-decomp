#ifndef GAME_INTERACTOR_INTERACTORVISUALIZER_H
#define GAME_INTERACTOR_INTERACTORVISUALIZER_H

#include "game/EHouse.h"
#include "common/types.h"
#include "common/eastl.h"

#include "common/EVec3.h"

// Wii: EOrderTableData, one entry of the house's draw order table. 0x3C bytes: the resource
// set's vector of them is indexed with a divide by 60 (ObjectManipulator::PreDraw).
struct EOrderTableData {
    u8 pad_0x0[0x14];
    const EVec3 *mPos;   // 0x14
    u8 pad_0x18[0x14];
    int mPlayer;         // 0x2c
    u8 pad_0x30[0xc];
};


namespace InteractorModule {

class Interactor;
class DirectInteractor;
class FloorPainter;
class ObjectManipulator;
class RayInteractor;
class SimInteractor;
class WallManipulator;
class WallPainter;

// Wii: InteractorResourceSet, the models and draw entries the visualizer keeps for one
// interactor.
class InteractorResourceSet {
public:
    u8 pad_0x0[0x6c];
    eastl::vector<EOrderTableData, eastl::allocator> mOrderTable; // 0x6c

    void AddModel(u32 id); // 0x1510C8
    void AddShader(u32 id); // 0x151660
    void RemoveShader(u32 id); // 0x151968  Wii's name, from WallManipulator::OnStop

    // Wii: GetOrderTableData(index), inlined on PS2 (ObjectManipulator::PreDraw).
    EOrderTableData *GetOrderTableData(u32 index)
    {
        if (index < mOrderTable.size())
            return &mOrderTable[index];
        return 0;
    }
};

// Wii: InteractorVisualizer, which draws every interactor's cursor and previews. The
// interactors' PreDraw and Draw pass themselves to the overload for their class.
class InteractorVisualizer {
public:
    // Wii: one draw-table entry per player at the start; PreDraw fills the player's.
    EOrderTableData *mOrderData[2]; // 0x00

    InteractorResourceSet *CreateResourceSet(Interactor &i);          // 0x159B48
    InteractorResourceSet *GetInteractorResourceSet(Interactor *i);   // 0x15A078
    int CreateResources(ObjectManipulator &m);      // 0x158380
    void CreateResources(WallManipulator &m);       // 0x156258
    void CreateResources(FloorPainter &p);          // 0x1547A0
    // Wii: CreateResources(SimInteractor &), inlined into SimInteractor::OnCreate.
    int CreateResources(SimInteractor &s);
    int CreateResources(RayInteractor &r);          // the same, into RayInteractor::OnCreate
    // Both ObjectManipulator::OnDestroy and SimInteractor::OnDestroy call this one address,
    // so it takes the base: Wii's DestroyResourceSet(Interactor &).
    void DestroyResourceSet(Interactor &i);         // 0x159ED0
    void DestroyResources(FloorPainter &p);         // 0x178788
    int CreateResources(DirectInteractor &d);       // 0x178898
    int DestroyResources(DirectInteractor &d);      // 0x1788A0
    void PreDraw(DirectInteractor &d);              // 0x1788A8
    void Draw(DirectInteractor &d);                 // 0x178908, not written yet
    void PreDraw(FloorPainter &p);                  // 0x1787A8
    void Draw(FloorPainter &p);                     // 0x1549B0
    void Draw(WallPainter &p);                      // 0x155B68
    void Draw(WallManipulator &m);                  // 0x156D90
    void Draw(ObjectManipulator &m);                // 0x159158
    void Draw(SimInteractor &s);                    // 0x159270

    static class ERC *s_pERC;       // 0x491FE8
    static f32 s_gridDrawOffset[];  // 0x491FF0  one height per lot
};

}

#endif
