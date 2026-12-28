#include "common/EBound3.h"
#include "game/level/ERLevel.h"
#include "game/simulator/core/cXMTObject.h"

// The rectangle of tiles a roof's parts cover, to whole tiles.
void WallPostCollection::FindRoofBounds(cXObject *object, EBound3 &bounds)
{
    object->IsRoof();
    bounds.mMax.x = 0.0f;
    bounds.mMax.y = 0.0f;
    bounds.mMin.x = 64.0f;
    bounds.mMin.y = 64.0f;
    for (cXMTObject *part = object->GetMTObject()->GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject()) {
        FTilePt location = part->GetLocationRef();
        f32 y = location.mX * 0.0625f;
        f32 x = location.mY * 0.0625f;
        if (y > bounds.mMax.y)
            bounds.mMax.y = y;
        if (y < bounds.mMin.y)
            bounds.mMin.y = y;
        if (x > bounds.mMax.x)
            bounds.mMax.x = x;
        if (x < bounds.mMin.x)
            bounds.mMin.x = x;
    }
    bounds.mMin.x = (int)(bounds.mMin.x - 0.5f);
    bounds.mMin.y = (int)(bounds.mMin.y - 0.5f);
    bounds.mMax.x = (int)(bounds.mMax.x + 0.5f);
    bounds.mMax.y = (int)(bounds.mMax.y + 0.5f);
    bounds.mMin.z = 0.0f;
    bounds.mMax.z = 0.0f;
}
