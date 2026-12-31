#include "game/animation/SAnimator2.h"
#include "game/simulator/core/cXObject.h"

// Wii's name. Moves a point to the nearest one on the route: on the leg that ends at the index, on the first
// for 0, or on any for a negative index. Off the route it does nothing.
void TileList::FindNearestPoint(FTilePt *tile, int index)
{
    int first = 0;
    int last = 0;
    if (index < 0) {
        first = 0;
        last = size() - 3;
    } else if (index == 0) {
        last = 0;
        first = 0;
    } else if (index > 0) {
        last = index - 1;
        first = last;
    }
    if (first < 0 || first > size() - 3 || last < 0 || last > size() - 3)
        return;
    FTilePt point = *tile;
    FTilePt nearest = (*this)[first];
    f32 best = point.SquareDist(nearest);
    for (int i = first; i <= last; i++) {
        FTilePt start = (*this)[i];
        FTilePt end = (*this)[i + 1];
        f32 dx = start.mX - end.mX;
        f32 dy = start.mY - end.mY;
        f32 px = point.mX - end.mX;
        f32 py = point.mY - end.mY;
        f32 dot = px * dx + py * dy;
        f32 length = dx * dx + dy * dy;
        f32 t = dot / length;
        if (t < 0.0f)
            t = 0.0f;
        else if (t > 1.0f)
            t = 1.0f;
        FTilePt on(end, start, t);
        f32 distance = point.SquareDist(on);
        if (distance < best) {
            best = distance;
            nearest = on;
        }
    }
    *tile = nearest;
}
