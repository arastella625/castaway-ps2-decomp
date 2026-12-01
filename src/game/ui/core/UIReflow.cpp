#include "game/ui/core/UIReflow.h"
#include "game/simulator/core2/TreeStack.h"

UIReflow::UIReflow()
{
    mBuffer = 0;
    field_0x4 = 0;
    field_0x8 = 0;
    field_0xc = 0;
    field_0x10 = 0;
    field_0x14 = false;
}

UIReflow::~UIReflow()
{
    if (mBuffer) {
        MainHeap()->Free(mBuffer);
        mBuffer = 0;
    }
}
