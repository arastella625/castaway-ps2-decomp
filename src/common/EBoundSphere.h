#ifndef COMMON_EBOUNDSPHERE_H
#define COMMON_EBOUNDSPHERE_H

#include "common/types.h"
#include "common/EVec3.h"

// Wii: EBoundSphere, a centre and a radius (EMidLotInstance::GetBoundSphere copies it).
struct EBoundSphere {
    EVec3 mCenter; // 0x00
    f32 mRadius;   // 0x0c

    // Wii: __ct__12EBoundSphereFv; inlined in ERModel's constructor.
    EBoundSphere()
    {
        mCenter = EVec3(0.0f);
        mRadius = 0.0f;
    }

    // Wii: __as__12EBoundSphereFRC12EBoundSphere, a call there; member by member, so the radius
    // goes through a float register.
    EBoundSphere &operator=(const EBoundSphere &other)
    {
        mCenter = other.mCenter;
        mRadius = other.mRadius;
        return *this;
    }
};
STATIC_ASSERT(EBoundSphere_size, sizeof(EBoundSphere) == 0x10);

#endif
