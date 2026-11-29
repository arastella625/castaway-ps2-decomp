#ifndef GAME_INTERACTOR_RAYMANIPULATOR_H
#define GAME_INTERACTOR_RAYMANIPULATOR_H

#pragma interface

#include "game/interactor/Interactor.h"

namespace InteractorModule {

// Wii: RayManipulator, the base of the build-mode tools (object, wall and floor). It adds
// UpdateObjectGrabOffset to Interactor's vtable. PS2 vtable 0x4B1448. Its fields are not
// mapped yet; the padding runs to 0x190, ObjectManipulator's first known field, which is an
// upper bound on the size.
class RayManipulator : public Interactor {
public:
    u8 pad_0x6c[0x124];

    virtual ~RayManipulator();  // 0x16E5D8, not written yet
    virtual void Update(float seconds);
    virtual void GetInteractorInfo(InteractorInfo &info);
    virtual void UpdateObjectGrabOffset(const EVec3 &a);
};

}

#endif
