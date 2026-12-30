#include "game/ISimsObjectModel.h"
#include "game/simulator/core/cXObject.h"

void IShrubObject::Create(cXObject *object, EHouse *house)
{
    mObject = object;
    mHouse = house;
    IShrubObject::SetObjOrient();
    SetInitalObjectState();
    if (mData.mModel)
        Init();
}

// Byte 7 of the definition's block at 0xc0, next to the one IsMultiTilePart reads.
bool ISimsCounterTopObject::IsSinkId(cXObject *object)
{
    return object && object->GetDef() && *(u8 **)&object->GetDef()[0x60]
        && (*(u8 **)&object->GetDef()[0x60])[7] != 0;
}
