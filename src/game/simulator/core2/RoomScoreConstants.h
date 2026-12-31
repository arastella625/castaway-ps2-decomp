#ifndef GAME_SIMULATOR_CORE2_ROOMSCORECONSTANTS_H
#define GAME_SIMULATOR_CORE2_ROOMSCORECONSTANTS_H

// The vtable stays an external symbol, so the rebuild links the game's copy.
#pragma interface

#include "common/types.h"

// Wii: GlobalConstantsClient, something that reads its numbers from a table of FloatConstants.
class GlobalConstantsClient {
public:
    virtual u32 GetFileID();
    virtual s16 GetID();
    virtual void UpdateConstants() = 0;
};

// Wii: RoomScoreConstants, the numbers ComputeRoom and ComputeRooms work with.
class RoomScoreConstants : public GlobalConstantsClient {
public:
    virtual void UpdateConstants(); // 0x1B8700
};
extern RoomScoreConstants sTheClient; // 0x510500  Wii's name

// Wii's names. The values in brackets are what UpdateConstants falls back on.
extern f32 sLightContributionFactor; // 0x4923D8  (30)
extern f32 sAreaScoreClip;           // 0x510594  (60)
extern f32 sAreaScoreLowLimit;       // 0x510598  (-30)
extern f32 sAreaScoreRange;          // 0x51059C  (to 30)
extern f32 sLightScoreLowLimit;      // 0x5105A0  (-20)
extern f32 sLightScoreRange;         // 0x5105A4  (to 20)
extern f32 sEffectiveAreaLowClip;    // 0x5105A8  (10)
extern f32 sEffectiveAreaHighClip;   // 0x5105AC  (45)
extern f32 sRoomImpactMultiplier;    // 0x5105B0  (10)
extern f32 sOutdoorBadMultiplier;    // 0x5105B4  (2)
extern f32 sOutdoorGoodMultiplier;   // 0x5105B8  (1)
extern f32 sOutdoorObjectDivisor;    // 0x5105BC  (3)
extern f32 sOutdoorDaylightBonus;    // 0x5105C0  (0)
extern f32 sOutdoorDawnDuskBonus;    // 0x5105C4  (-20)
extern f32 sOutdoorNightBonus;       // 0x5105C8  (-50)
extern f32 sFloorScoreRange;         // 0x5105CC  (to 0)
extern f32 sFloorScoreLowLimit;      // 0x5105D0  (-40)
extern f32 sWallScoreRange;          // 0x5105D4  (to 0)
extern f32 sWallScoreLowLimit;       // 0x5105D8  (-40)

#endif
