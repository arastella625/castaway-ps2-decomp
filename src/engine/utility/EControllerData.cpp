#include "engine/utility/EController.h"

// Wii: forgets the frame's input. With keepHeld clear, the held masks become ~0 so that
// buttons still down are not taken as new presses.
void EControllerData::Clear(bool keepHeld)
{
    int i;

    field_0xc = 0;
    field_0x1c = 0;
    field_0x24 = 0;
    field_0x78 = 0;
    for (i = 0; i < 2; i++) {
        mAxisA[i].x = mAxisA[i].y = mAxisB[i].x = mAxisB[i].y = 0.0f;
        mAxisC[i].x = mAxisC[i].y = mAxisD[i].x = mAxisD[i].y = 0.0f;
        mStickState[i].a = mStickState[i].b = 0;
    }
    if (!keepHeld) {
        mHeldA = mHeldB = 0xFFFFFFFF;
    } else {
        mHeldA = mHeldB = 0;
    }
    field_0x0 = 0;
    field_0x4 = 0;
    field_0x8 = 0;
    field_0x18 = 0;
    field_0x20 = 0;
    for (i = 0; i < 32; i++) {
        mBitsB &= ~(1 << i);
        mBitsA &= ~(1 << i);
    }
}
