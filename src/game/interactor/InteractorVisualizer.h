#ifndef GAME_INTERACTOR_INTERACTORVISUALIZER_H
#define GAME_INTERACTOR_INTERACTORVISUALIZER_H

#include "common/types.h"

#include "common/EVec3.h"

// Wii: EOrderTableData, one entry of the house's draw order table.
struct EOrderTableData {
    u8 pad_0x0[0x14];
    const EVec3 *mPos;   // 0x14
    u8 pad_0x18[0x14];
    int mPlayer;         // 0x2c
};

// Wii: EHouse. Only the draw-table insert is declared.
class EHouse {
public:
    void InsertHouseObject(EOrderTableData *data); // 0x347AB0
};

namespace InteractorModule {

class Interactor;
class FloorPainter;
class ObjectManipulator;
class SimInteractor;
class WallManipulator;

// Wii: InteractorVisualizer, which draws every interactor's cursor and previews. The
// interactors' PreDraw and Draw pass themselves to the overload for their class.
class InteractorVisualizer {
public:
    // Wii: one draw-table entry per player at the start; PreDraw fills the player's.
    EOrderTableData *mOrderData[2]; // 0x00

    void CreateResources(ObjectManipulator &m);     // 0x158380
    // Both ObjectManipulator::OnDestroy and SimInteractor::OnDestroy call this one address,
    // so it takes the base: Wii's DestroyResourceSet(Interactor &).
    void DestroyResourceSet(Interactor &i);         // 0x159ED0
    void PreDraw(FloorPainter &p);                  // 0x1787A8
    void Draw(FloorPainter &p);                     // 0x1549B0
    void Draw(WallManipulator &m);                  // 0x156D90
    void Draw(ObjectManipulator &m);                // 0x159158
    void Draw(SimInteractor &s);                    // 0x159270
};

}

#endif
