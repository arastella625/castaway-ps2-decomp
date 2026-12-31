#ifndef GAME_INTERACTOR_WALLTOOLINLINE_H
#define GAME_INTERACTOR_WALLTOOLINLINE_H

#include "common/EVec3Length.h"
#include "game/interactor/Interactor.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"

// What the wall tool, the wallpaper tool and the visualizer share.

// Wii: WallStyle's IsDoorStyle, IsGateStyle, IsDoorlikeStyle and IsWindowStyle.
inline int IsDoorStyle(int style)
{
    int door = 0;
    if (style == 3 || style == 5 || style == 6 || style == 0xf || style == 0x17)
        door = 1;
    return door;
}

inline int IsGateStyle(int style) { return (u32)(style - 0x11) < 5; }

inline int IsDoorlikeStyle(int style)
{
    int doorlike = 0;
    if (IsDoorStyle(style) || IsGateStyle(style))
        doorlike = 1;
    return doorlike;
}

inline int IsWindowStyle(int style)
{
    int window = 0;
    if (style == 0x16)
        window = 1;
    return window;
}

// Wii's name. core/TileWalls.cpp has the bool one its two tests inline.
inline int IsFenceStyle(int style)
{
    int fence = 0;
    if (style == 2 || style == 0xc || style == 0xd || style == 0xe || style == 0x10)
        fence = 1;
    return fence;
}

namespace InteractorModule {

// The direction a quarter turn from each of the eight. Wii: _PerpTilePointTab, a static of
// EorGetAdjacentTile.
extern const int kPerpTilePoint[]; // 0x4B0030

// Wii's name. A wall is shared by two tiles, and its paper is kept with the tile on the side it
// is seen from: this moves the line to the tiles on that side, or picks the diagonal's side.
inline void EorGetAdjacentTile(int &segment, int side, int &diagonal, CTilePt &from, CTilePt &to)
{
    if (segment == 0x10) {
        diagonal = side ? 2 : 4;
    } else if (segment == 0x20) {
        diagonal = side == 0 ? 3 : 1;
    } else {
        int direction = CTilePt::GetTileDirection(from, to);
        int perp = kPerpTilePoint[direction];
        if (segment == 1 && side == 0) {
            segment = TileWalls::GetOppositeSegment(segment);
            from -= CTilePt::sDirections[perp];
            to -= CTilePt::sDirections[perp];
        } else if (segment == 2 && side == 1) {
            segment = TileWalls::GetOppositeSegment(segment);
            from += CTilePt::sDirections[perp];
            to += CTilePt::sDirections[perp];
        }
    }
}

// EVec3::Normalize for a line whose z was cleared. PS2 leaves z out of the length and out of the
// scaling, and loads the 0 before the root. Name ours.
inline void NormalizeOnGround(EVec3 &v)
{
    f32 zero = 0.0f;
    f32 length = MagXY(v);
    if (length != zero) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
    }
}

// Wii's name. The Wii calls operator[]; through it the loop's test stays at the top here.
inline void IncrementSellCountForPattern(int pattern, eastl::vector<PatternSellCount, eastl::allocator> &sold)
{
    bool found = false;
    for (int i = 0; i < (int)sold.size(); i++) {
        if (sold.mpBegin[i].mPattern == pattern) {
            sold.mpBegin[i].mCount++;
            found = true;
            break;
        }
    }
    if (!found) {
        PatternSellCount entry;
        entry.mPattern = pattern;
        entry.mCount = 1;
        sold.push_back(entry);
    }
}

}

#endif
