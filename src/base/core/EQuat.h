#ifndef BASE_CORE_EQUAT_H
#define BASE_CORE_EQUAT_H

#include "common/EVec3.h"

// Wii: EQuat, a rotation. The members that build one return it.
struct EQuat {
    f32 x, y, z, w;

    EQuat() {}
    EQuat(f32 x_, f32 y_, f32 z_, f32 w_) : x(x_), y(y_), z(z_), w(w_) {}
    EQuat(const EQuat &other) : x(other.x), y(other.y), z(other.z), w(other.w) {}

    void Id() // Wii: a function, inlined on PS2 (AwarenessManager::GetFirstNodeRotation)
    {
        x = y = z = 0.0f;
        w = 1.0f;
    }
    EQuat &FromMat4(const EMat4 &mat);          // 0x3CAFC0
    f32 ExtractAxisRotation(const EVec3 &axis) const; // 0x3CB1D0
    void ToMat4(EMat4 &out) const;              // 0x3DD280
    EQuat &SetEuler(f32 a, f32 b, f32 c);       // 0x3DD348
    EQuat &Scale(f32 amount, const EQuat &q);   // 0x3DD458
    EQuat &Set(f32 a, f32 b, f32 c);            // 0x3CB2D8  Wii's name
    EQuat &Set(const EVec3 &axis, f32 angle);   // 0x3DD550
    void Interpolate(f32 t, const EQuat &a, const EQuat &b); // 0x3CB860, our name
    EQuat &Slerp(f32 t, const EQuat &a, EQuat b); // 0x3CB4E0
};

#endif
