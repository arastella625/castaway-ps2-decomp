#ifndef GAME_INTERACTOR_RAYMANIPULATOR_H
#define GAME_INTERACTOR_RAYMANIPULATOR_H

#pragma interface

#include "game/interactor/BlueprintInteractor.h"

namespace InteractorModule {

// Wii: RayManipulator, the base of the build-mode tools (object, wall and floor). It adds
// UpdateObjectGrabOffset to Interactor's vtable. PS2 vtable 0x4B1448. Its fields are not
// mapped yet; the padding runs to 0x18c, FloorPainter's and ObjectManipulator's first known field, which is an
// upper bound on the size.
class RayManipulator : public BlueprintInteractor {
public:
    u8 pad_0x70[0x11c];

    virtual ~RayManipulator();  // 0x16E5D8, not written yet
    virtual void Update(float seconds);
    virtual void GetInteractorInfo(InteractorInfo &info);
    virtual void UpdateObjectGrabOffset(const EVec3 &a);

    // Wii: m_blueprintMode or the byte at +0x1A0; PS2 reads only the flag.
    int AllowCursorNavigate() const;
};

}

#endif
