// The game calls CTilePt's Set here; InteractorUtils.cpp has the inline ones.
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizerInline.h"
#include "game/simulator/core/CTilePt.h"

// The first and the last tile a line of wall runs along. The corners are half a tile off the
// tiles' centres, and which side the line's own tiles are on depends on where it goes.
void InteractorModule::ConvertVertsToTiles(const EVec3 &from, const EVec3 &to, CTilePt &fromTile, CTilePt &toTile)
{
    EVec2 a(ToEVec2(from));
    EVec2 b(ToEVec2(to));
    EVec2 centre(a.x - 0.5f, a.y + 0.5f);
    a = centre;
    centre.x = b.x - 0.5f;
    centre.y = b.y + 0.5f;
    b = centre;
    EVec2 along(ToEVec2(to - from));
    int signX = along.x < 0.0f ? -1 : 1;
    int signY = along.y < 0.0f ? -1 : 1;
    if (along.x == 0.0f || along.y == 0.0f) {
        if (along.x == 0.0f) {
            if (signY > 0) {
                a.y += 1.0f;
                b.y += 1.0f;
            }
            a.x += 1.0f;
            b.x += 1.0f;
            a.y -= 1.0f;
            b.y -= 1.0f;
        } else {
            if (signX <= 0) {
                a.x -= 1.0f;
                b.x -= 1.0f;
            }
            a.x += 1.0f;
            b.x += 1.0f;
        }
    } else if (signX < 0 && signY < 0) {
        a.y -= 1.0f;
        b.y -= 1.0f;
    } else if (signX > 0 && signY < 0) {
        a.x += 1.0f;
        b.x += 1.0f;
        a.y -= 1.0f;
        b.y -= 1.0f;
    } else if (signX > 0 && signY > 0) {
        a.x += 1.0f;
        b.x += 1.0f;
    }
    fromTile.Set(a.y, a.x, 0);
    toTile.Set(b.y, b.x, 0);
}
