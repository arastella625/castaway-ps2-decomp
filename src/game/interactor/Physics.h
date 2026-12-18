#ifndef GAME_INTERACTOR_PHYSICS_H
#define GAME_INTERACTOR_PHYSICS_H

#include "common/types.h"
#include "common/EVec3.h"

// Wii: Physics (game/unity), a point that moves: the live cursors and the plumb bob hold one.
// 0x30 bytes, from what follows it in RayInteractor and SimInteractor. The names are its
// setters'. The constructor zeroes every field; PlumbBob's (0x33A898) inlines it, the
// interactors call it.
class Physics {
public:
    EVec3 mPos;          // 0x00  Wii: PhysicsGetPos (DirectInteractor::GetInteractorInfo)
    EVec3 mVelocity;     // 0x0c
    EVec3 mAcceleration; // 0x18
    f32 mDrag;           // 0x24
    f32 mMaxVelocity;    // 0x28
    u32 pad_0x2c;

    Physics();  // 0x34DC18
    ~Physics(); // 0x34DC58

    const EVec3 &PhysicsGetPos() const { return mPos; }
    void PhysicsSetDrag(f32 drag) { mDrag = drag; }
    void PhysicsSetVelocity(const EVec3 &velocity) { mVelocity = velocity; }
    void PhysicsSetMaxVelocity(f32 velocity) { mMaxVelocity = velocity; }
    void PhysicsSetAcceleration(const EVec3 &acceleration) { mAcceleration = acceleration; }
};

#endif
