#include "game/simulator/core/IconGroupInline.h"

// The balloons are icons 0, 2 and 1 of group 1 for types 0, 2 and 1.
s16 IconGroup::GetBalloonSpriteID(BalloonType type)
{
    IconGroup group(1);
    s16 sprite = 0;
    switch (type) {
    case BALLOON_TYPE_0:
        sprite = group.GetSpriteID(0);
        break;
    case BALLOON_TYPE_2:
        sprite = group.GetSpriteID(2);
        break;
    case BALLOON_TYPE_1:
        sprite = group.GetSpriteID(1);
        break;
    }
    return sprite;
}
