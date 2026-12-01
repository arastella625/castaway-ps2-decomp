#ifndef GAME_INTERACTOR_WALLMANIPULATOR_H
#define GAME_INTERACTOR_WALLMANIPULATOR_H

#pragma interface

#include "game/interactor/RayManipulator.h"

namespace InteractorModule {

// Wii: WallManipulator, the wall tool. PS2 vtable 0x4B0D30.
class WallManipulator : public RayManipulator {
public:
    u8 pad_0x190[0x60];
    u32 mFlags;              // 0x1f0  Wii +0x208; bit 0x80 picks texgen mode 2

    virtual ~WallManipulator();  // 0x165348, not written yet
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

    int GetTexGenMode();
};

}

#endif
