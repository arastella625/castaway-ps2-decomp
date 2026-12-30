#ifndef GAME_EIOBJTILEBOUNDRECT_H
#define GAME_EIOBJTILEBOUNDRECT_H

#include "common/EVec2.h"
#include "common/EVec4.h"
#include "game/simulator/core/CTilePt.h"

// Wii: EIObjTileBoundRect, the rectangle around the tiles of a multi-tile object. An EVec4 on
// the Wii too: x and y are the least and greatest x, z and w those of y.
class EIObjTileBoundRect : public EVec4 {
public:
    EIObjTileBoundRect() : EVec4(0.0f) {}
    EIObjTileBoundRect(const CTilePt &tile) { Set(tile); }

    void AddTilePt(const CTilePt &tile);      // 0x338180
    void Set(const CTilePt &tile);            // 0x34D2C8
    int PtInRect(const CTilePt &tile) const;  // 0x34D350
    void GetCenter(EVec2 &center) const;      // 0x34D400

    int PtInRect(f32 px, f32 py) const { return px > x && px < y && py > z && py < w; }
};

#endif
