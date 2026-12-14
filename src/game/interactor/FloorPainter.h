#ifndef GAME_INTERACTOR_FLOORPAINTER_H
#define GAME_INTERACTOR_FLOORPAINTER_H

#pragma interface

#include "game/interactor/RayManipulator.h"

class FloorTile;

namespace InteractorModule {

// Wii: FloorPainter, the floor-tile tool. PS2 vtable 0x4B1338.
class FloorPainter : public RayManipulator {
public:
    u8 pad_0x190[0x54];
    FloorTile **mTiles;      // 0x1e4  Wii +0x1F8; one per floor in the floor set, OnCreate

    virtual ~FloorPainter();  // 0x1767C8, not written yet
    virtual void OnCreate();
    virtual void OnDestroy();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnStop();
    virtual void Update(float seconds);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandReleased(InteractorInputManager::InteractorCommand command);
    virtual void OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
    virtual void PreDraw(InteractorVisualizer &visualizer);
    virtual void Draw(InteractorVisualizer &visualizer);
};

}

#endif
