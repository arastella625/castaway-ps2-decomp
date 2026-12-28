#include "common/EVec2.h"
#include "common/EVec3.h"
#include "game/level/ERLevel.h"

bool CollisionMap::IsMeshUnroutable(const EVec3 &pos)
{
    f32 height;
    if (ERLevel::FindOuterLotIntersectionDown(pos, 1000.0f, height, &m_lastHit)) {
        if (m_lastHit.mSurface & 0x10)
            return false;
    }
    return true;
}
