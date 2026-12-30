#include "base/core/EStream.h"
#include "engine/graphics/EInstance.h"

EStream &operator<<(EStream &stream, EInstance *instance)
{
    return stream << (EStorable *)instance;
}

EStream &operator>>(EStream &stream, EInstance *&instance)
{
    EStorable *object;
    stream >> object;
    instance = (EInstance *)object;
    return stream;
}
