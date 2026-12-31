#ifndef GAME_MODELDAT_H
#define GAME_MODELDAT_H

#include "common/types.h"

// Wii's name: what EIObjectMan::CountObjects keeps for each model. Field names ours.
struct model_dat {
    int mSize;
    int mCount;
    f32 mCost;
};

#endif
