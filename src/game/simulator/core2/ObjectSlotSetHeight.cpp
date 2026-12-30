#include "game/simulator/core/cXObject.h"

// The height also gives the slot its height in tiles, +0x20; height 0 takes 1 or 5 from it.
void ObjectSlot::SetHeight(int height)
{
    mHeight = height;
    switch (height) {
    case 0:
        if (field_0x20 == 0.0f)
            mHeight = 1;
        else
            mHeight = 5;
        break;
    case 1:
        field_0x20 = 0.0f;
        break;
    case 2:
        field_0x20 = 1.0206207f;
        break;
    case 3:
    case 4:
    case 8:
        field_0x20 = 1.6329931f;
        break;
    }
}
