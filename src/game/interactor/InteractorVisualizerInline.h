#ifndef GAME_INTERACTOR_INTERACTORVISUALIZERINLINE_H
#define GAME_INTERACTOR_INTERACTORVISUALIZERINLINE_H

#include "engine/graphics/EGEVert.h"
#include "common/EVec3.h"

// What InteractorVisualizer's drawing functions and the wall tools share.

// Wii: EVec4::operator=(const EVec2 &) and EVec4::Set.
static inline void SetUV(EVec4 &to, const EVec2 &uv)
{
    to.x = uv.x;
    to.y = uv.y;
}

static inline void SetVec4(EVec4 &to, f32 x, f32 y, f32 z, f32 w)
{
    to.x = x;
    to.y = y;
    to.z = z;
    to.w = w;
}

// Wii: EVec3's operator const EVec2 &. As a cast in DrawRoomPreview's loop, GCC walks a
// pointer along the corners; through a function it works each one out, as the game does.
inline const EVec2 &ToEVec2(const EVec3 &v) { return (const EVec2 &)v; }

// Wii: EVec3's constructor from an EVec2.
inline EVec3 ToEVec3(const EVec2 &v) { return EVec3(v.x, v.y, 0.0f); }

namespace InteractorModule {

// Wii's name: the position `count` tiles on in a CTilePt direction, on the ground.
inline void GetAdjacentTileCoordinates(int direction, int count, EVec3 &pos)
{
    switch (direction) {
    case 0:
        pos.x -= count;
        break;
    case 1:
        pos.x += count;
        break;
    case 2:
        pos.y -= count;
        break;
    case 3:
        pos.y += count;
        break;
    case 4:
        pos.x -= count;
        pos.y -= count;
        break;
    case 5:
        pos.x += count;
        pos.y += count;
        break;
    case 6:
        pos.x -= count;
        pos.y += count;
        break;
    case 7:
        pos.x += count;
        pos.y -= count;
        break;
    }
    pos.z = 0.0f;
}

}

#endif
