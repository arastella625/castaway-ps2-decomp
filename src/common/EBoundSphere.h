#ifndef COMMON_EBOUNDSPHERE_H
#define COMMON_EBOUNDSPHERE_H

#include "common/types.h"
#include "common/EVec3.h"

// Wii: EBoundSphere, a centre and a radius (EMidLotInstance::GetBoundSphere copies it).
struct EBoundSphere {
    EVec3 mCenter; // 0x00
    f32 mRadius;   // 0x0c

    // Wii: __ct__12EBoundSphereFv. It leaves the sphere as it is (RainEffect::CreateRainInstance).
    EBoundSphere() {}
    // Every member the same (ERModel's constructor).
    explicit EBoundSphere(f32 v)
    {
        mCenter = EVec3(v);
        mRadius = v;
    }

    // The radius is left for later (EAnimController::CalcVisibilitySphere).
    EBoundSphere(const EVec3 &center) { mCenter = center; }
    EBoundSphere(const EBoundSphere &other)
    {
        mCenter = other.mCenter;
        mRadius = other.mRadius;
    }

    // Wii: __ct__12EBoundSphereFRC5EVec3f (BranchInstance::VisibilityTest).
    EBoundSphere(const EVec3 &center, f32 radius)
    {
        mCenter = center;
        mRadius = radius;
    }

    EBoundSphere &Combine(const EBoundSphere &a, const EBoundSphere &b); // 0x3C5B70  Wii's name

    // Wii: __as__12EBoundSphereFRC12EBoundSphere, a call there; member by member, so the radius
    // goes through a float register.
    EBoundSphere &operator=(const EBoundSphere &other)
    {
        mCenter = other.mCenter;
        mRadius = other.mRadius;
        return *this;
    }
    // Every member the same (EIStaticModel's constructor).
    EBoundSphere &operator=(f32 v)
    {
        mCenter = EVec3(v);
        mRadius = v;
        return *this;
    }
};
STATIC_ASSERT(EBoundSphere_size, sizeof(EBoundSphere) == 0x10);

#endif
