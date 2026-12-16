#ifndef GAME_UI_TARGETS_TSC6_HUTIO_H
#define GAME_UI_TARGETS_TSC6_HUTIO_H

#include "common/types.h"

class CTilePt;
class cXObject;

// Wii: HUTIO, the hut's file reader, as it places one. Only what its functions here use.
class HUTIO {
public:
    cXObject *mPlacementObject; // 0x0  Wii +0x4. Name ours.

    int AddObject(const CTilePt &tile, int rotation, int guid); // 0x2EEBB8
    void DeleteHutPlacementObject(); // 0x2F9D80
};

#endif
