#include "game/EIFloor.h"

const char *EIFloor::GetInstName(EInstance::InstType &type)
{
    type = EInstance::INST_TYPE_FLOOR;
    return "I'm an EIFloor obj";
}
