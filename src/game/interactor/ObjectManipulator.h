#ifndef GAME_INTERACTOR_OBJECTMANIPULATOR_H
#define GAME_INTERACTOR_OBJECTMANIPULATOR_H

#pragma interface

#include "game/interactor/RayManipulator.h"

namespace InteractorModule {

// Wii: PlacementObject, the object a grab or place tool carries (0x34 bytes on PS2, 0x30 on
// Wii: ObjectManipulator's next field is at 0x1c4). Its destructor is not virtual: the
// manipulators' destructors call it directly with 2.
class PlacementObject {
public:
    u8 pad_0x0[0x34];

    ~PlacementObject();  // 0x179620
    void Initialize();   // 0x179A70  Wii: GrabManipulator::OnStart calls it
};

// Wii: ObjectManipulator, the base of the grab and place tools. PS2 vtable 0x4B1170.
// Its fields after RayManipulator's are PS2 = Wii - 0x14 where both are known.
class ObjectManipulator : public RayManipulator {
public:
    PlacementObject mPlacement; // 0x190  Wii +0x1A8
    EVec3 mGrabOffset;       // 0x1c4  Wii +0x1D8; UpdateObjectGrabOffset
    u8 pad_0x1d0[0x14];
    int field_0x1e4;         // 0x1e4  Wii byte +0x1F4; OnStop leaves blueprint mode when set
    int field_0x1e8;         // 0x1e8  Wii byte +0x1F5
    int mMoved;              // 0x1ec  Wii byte +0x1F6; set when the first axis moves

    virtual ~ObjectManipulator();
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
