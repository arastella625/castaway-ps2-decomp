#include "game/level/EStorable.h"

// Wii: IsExactType, through a null check because callers hold EStorable pointers.
bool EStorable::IsExactType(const ETypeInfo *type) const
{
    bool exact;
    if (!this)
        exact = false;
    else
        exact = GetTypeInfo() == type;
    return exact;
}

EStorable *EStorable::DynamicCast(const ETypeInfo *type)
{
    if (this)
        return GetTypeInfo()->IsDerivedFrom(type) ? this : 0;
    return 0;
}
