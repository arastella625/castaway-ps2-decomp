#ifndef GAME_INTERACTOR_OBJECTMANIPULATOR_H
#define GAME_INTERACTOR_OBJECTMANIPULATOR_H

#pragma interface

#include "game/interactor/RayManipulator.h"

namespace InteractorModule {

// Wii: ObjectManipulator, the base of the grab and place tools. PS2 vtable 0x4B1170.
// Its fields after RayManipulator's are PS2 = Wii - 0x14 where both are known.
class ObjectManipulator : public RayManipulator {
public:
    u8 pad_0x190[0x34];      // 0x190  a PlacementObject starts here (the destructor's call)
    EVec3 mGrabOffset;       // 0x1c4  Wii +0x1D8; UpdateObjectGrabOffset
    u8 pad_0x1d0[0x1c];
    int mMoved;              // 0x1ec  Wii byte +0x1F6; set when the first axis moves

    virtual ~ObjectManipulator();  // 0x178B70, not written yet
    virtual void OnCreate();
    virtual void OnDestroy();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnStop();
    virtual void Update(float seconds);
    virtual void UpdateObjectHighlights(EIObjectMan *man);
    virtual void OnCommandReleased(InteractorInputManager::InteractorCommand command);
    virtual void OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value);
    virtual void UpdateOverlapIntersection(OverlapData *data);
    virtual void PreDraw(InteractorVisualizer &visualizer);
    virtual void Draw(InteractorVisualizer &visualizer);
    virtual void UpdateObjectGrabOffset(const EVec3 &offset);
};

}

#endif
