#include "common/EGlobal.h"
#include "game/simulator/core/CTilePt.h"

// Wii: WallTile, a wallpaper of the wall set. Its id is what callers read.
class WallTile {
public:
    u32 pad_0x0[2];
    u32 mID; // 0x08  name ours
};

// The six wall segments in the order the editor counts them.
extern int s_wallSegments[6]; // 0x49AAE8  name ours

int RemapWallId(int segment)
{
    for (int i = 0; i < 6; i++) {
        if (s_wallSegments[i] == segment)
            return i;
    }
    return -1;
}

// Every wallpaper is the first of the set.
u32 RemapWallpaperId(u32 id)
{
    return (*_globals.mWallSet)[0]->mID;
}
