#ifndef GAME_EIWALLPART_H
#define GAME_EIWALLPART_H

#include "common/types.h"
#include "common/EVec3.h"

class EInstance;
class ELevelDrawData;
template <class T> class TNodeList;

// Wii: EIWallPart, a piece of wall the level draws. Only what is called so far.
class EIWallPart {
public:
    // Wii's name. EHouse's constructor gives it to the level to draw the walls' shadows outside.
    static void DrawOutsideShadows(const TNodeList<EInstance *> &instances, const EVec3 &pos,
                                   ELevelDrawData &data); // 0x31B020
};

#endif
