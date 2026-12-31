// The game calls the tile's constructor and destructor here.
#define CTILEPT_DECLARE_ONLY
#include "common/EVec4.h"
#include "game/EIFloor.h"
#include "game/level/ELightGrid.h"
#include "game/level/LevelLightingTuning.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"

extern "C" f32 fabsf(f32 x);

// Wii: EFloorVertexSpan, a run of tile corners in one row. Field names ours.
struct EFloorVertexSpan {
    u8 mRow;
    u8 mFirst;
    u8 mLast;
};

// Wii's names, inlined on PS2. The floor's corners are lit from straight above: a light counts by
// how steeply it falls and how near it is. A portal's light with nothing on its other side has no
// colour and goes into w, the share of the sky.
static inline f32 NGCFastInvSqrt(f32 x)
{
    __asm__ __volatile__("rsqrt.s %0,%1,%0" : "=f"(x) : "f"(1.0f), "0"(x));
    return x;
}

static inline void LightVertex(const EVec3 &pos, int room, const ELightGrid &grid,
                               const ELightGrid::LightData *lights, EVec4 *out)
{
    const ELightGrid::RoomData &data = grid.mRooms[room];
    EVec4 sum(0.0f);
    const s16 *indices = grid.GetLightsAtLocation(pos, room);
    int index;
    for (int i = 0; i < 4 && (index = indices[i]) != -1; i++) {
        const ELightGrid::LightData *entry = &lights[index];
        const ELightGrid::LightData &light = *entry;
        EVec3 lightPos(light.mPos);
        EVec4 color(light.mColor);
        color.w = 0.0f;
        f32 falloff = light.mFalloff;
        EVec3 to;
        to.x = lightPos.x - pos.x;
        to.y = lightPos.y - pos.y;
        to.z = lightPos.z;
        f32 inverse = NGCFastInvSqrt(to.x * to.x + to.y * to.y + to.z * to.z);
        falloff *= inverse;
        falloff *= falloff;
        f32 scale = fabsf(to.z * inverse) * (falloff <? 1.0f);
        if (room) {
            EILight *source = light.mLight;
            if (source->GetLightType() == 4) {
                s16 id;
                s16 sub;
                source->GetOtherSide(id, sub);
                if (sub == 0) {
                    color.x = color.y = color.z = 0.0f;
                    color.w = source->mIntensity;
                }
            }
        }
        sum += scale * color;
    }
    sum.w += data.mPortalLumina;
    *out = sum;
}

// Whether a tile has a wall on its near sides, or the first diagonal. Name ours.
static inline bool HasNearWall(const CTilePt &tile)
{
    TileWalls walls = gFixedWorld->GetWall(tile);
    for (int segment = walls.First(); segment; segment = walls.Next(segment)) {
        if (segment & 0x23)
            return true;
    }
    return false;
}

static inline bool IsOpen(const CTilePt &tile)
{
    return !HasNearWall(tile);
}

// Darkens a corner where walls stand, and the one in the next row when that has none of its own.
// BUG: `index` stays in the next row for the tile's other walls. Name ours.
static inline void DarkenVertex(const EVec3 &pos, int index, EVec4 *out)
{
    CTilePt tile(pos.y, pos.x, 1);
    TileWalls walls = gFixedWorld->GetWall(tile);
    f32 scale = g_levelLightingTuning.mFloorWallScale;
    for (int segment = walls.First(); segment; segment = walls.Next(segment)) {
        if (segment & 0x21) {
            out[index] *= scale;
        } else if (segment & 2) {
            out[index] *= scale;
            CTilePt next(pos.y + 1.0f, pos.x, 1);
            if (IsOpen(next)) {
                index += 63;
                out[index] *= scale;
            }
        } else if (segment & 0x10) {
            CTilePt next(pos.y + 1.0f, pos.x, 1);
            if (IsOpen(next)) {
                index += 63;
                out[index] *= scale;
            }
        }
    }
}

// Wii's name. The light on each corner of the floor's tiles, into a buffer for the whole lot.
void EvaluateLightAtVertices(int room, const ELightGrid &grid, const ELightGrid::LightData *lights,
                             EFloorVertexSpan *spans, int count, EVec4 *out)
{
    EVec3 pos;
    for (int i = 0; i < count; i++) {
        const EFloorVertexSpan *span = spans + i;
        int last = span->mLast;
        int first = span->mFirst;
        int y = span->mRow;
        int row = y * 63;
        pos.y = y;
        for (int x = first; x <= last; x++) {
            pos.x = x;
            int index = x + row;
            LightVertex(pos, room, grid, lights, &out[index]);
        }
    }
    for (int i = 0; i < count; i++) {
        const EFloorVertexSpan *span = spans + i;
        int last = span->mLast;
        int first = span->mFirst;
        int y = span->mRow;
        int row = y * 63;
        pos.y = y;
        for (int x = first; x <= last; x++) {
            pos.x = x;
            int index = x + row;
            if (room)
                DarkenVertex(pos, index, out);
        }
    }
}
