#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "game/EHouse.h"
#include "game/ERoomWall.h"

// For a vector whose z is 0: reads it and puts it back.
static inline void NormalizeFlat(EVec3 &v)
{
    f32 z = v.z;
    f32 length = MagXY(v);
    if (length != 0.0f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z = z;
    }
}

// Moves the ends of a run, given as the middles of its tiles, to where its wall starts and stops:
// onto the segment's edge of the tile, a little past the corners.
void ERoomWall::GetWallDims(int segment, int side, EVec3 &start, EVec3 &end)
{
    start.z = 0.0f;
    end.z = 0.0f;
    const EHouse *house = _globals.mHouse;
    start.x += house->mPos.x;
    start.y += house->mPos.y;
    end.x += house->mPos.x;
    end.y += house->mPos.y;
    EVec3 half(0.5f, 0.5f, 0.0f);
    switch (segment) {
    case 8:
        start.y -= 0.55f;
        end.y += 0.55f;
        start.x += 0.45f;
        end.x += 0.45f;
        break;
    case 4:
        start.x -= 0.55f;
        end.x += 0.55f;
        start.y += 0.45f;
        end.y += 0.45f;
        break;
    case 1:
        start.x -= 0.55f;
        end.x += 0.55f;
        start.y -= 0.45f;
        end.y -= 0.45f;
        break;
    case 2:
        start.y -= 0.55f;
        end.y += 0.55f;
        start.x -= 0.45f;
        end.x -= 0.45f;
        break;
    case 0x20: {
        start -= half;
        end += half;
        EVec3 along = end - start;
        EVec3 normal(along.y, -along.x, 0.0f);
        NormalizeFlat(normal);
        normal = normal * 0.05f;
        if (side == 1) {
            start += normal;
            end += normal;
        } else {
            start -= normal;
            end -= normal;
        }
        break;
    }
    case 0x10: {
        start += half;
        end -= half;
        start.x -= 1.0f;
        end.x += 1.0f;
        EVec3 along = end - start;
        EVec3 normal(along.y, -along.x, 0.0f);
        NormalizeFlat(normal);
        normal = normal * 0.05f;
        if (side == 2) {
            start += normal;
            end += normal;
        } else {
            start -= normal;
            end -= normal;
        }
        break;
    }
    }
}
