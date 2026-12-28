#include "engine/graphics/EAnimNodeData.h"

// Apart from EAnimNodeData.cpp, which emits the vtables these store: the rebuild links such a
// reference only when another object has the vtable.
EAnimNodeDataPos::EAnimNodeDataPos()
{
    field_0x20 = 0;
}

EMorphWeightChannelNodeDataPos::EMorphWeightChannelNodeDataPos()
{
    mWeight = 0;
}
