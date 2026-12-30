#include "game/simulator/objectdata/XObjLang.h"

int ObjectDataBehaviorConstants::CountValues() const
{
    return mCount & 0x7fff;
}
