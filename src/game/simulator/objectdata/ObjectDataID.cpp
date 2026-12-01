#include "game/simulator/core/Behavior.h"

// Wii order: the two constructors, operator=, operator< (not kept on PS2), operator==, then
// the two setters.

ObjectDataID::ObjectDataID(u32 resFile, u16 id)
{
    field_0x0 = resFile;
    field_0x4 = id;
}

ObjectDataID::ObjectDataID(const ObjectDataID &other)
{
    field_0x0 = other.field_0x0;
    field_0x4 = other.field_0x4;
}

ObjectDataID &ObjectDataID::operator=(const ObjectDataID &other)
{
    field_0x0 = other.field_0x0;
    field_0x4 = other.field_0x4;
    return *this;
}

bool ObjectDataID::operator==(const ObjectDataID &other) const
{
    return field_0x0 == other.field_0x0 && field_0x4 == other.field_0x4;
}

void ObjectDataID::SetNamespaceID(u32 id)
{
    field_0x0 = id;
}

void ObjectDataID::SetResourceID(u16 id)
{
    field_0x4 = id;
}
