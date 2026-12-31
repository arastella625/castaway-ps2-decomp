#ifndef GAME_SIMULATOR_CORE_NEIGHBORHOODCONSTANTS_H
#define GAME_SIMULATOR_CORE_NEIGHBORHOODCONSTANTS_H

#pragma interface

#include "game/simulator/core2/RoomScoreConstants.h" // GlobalConstantsClient

// Wii: NeighborhoodConstants, the numbers for families and their lots.
class NeighborhoodConstants : public GlobalConstantsClient {
public:
    virtual void UpdateConstants(); // 0x203210
};
extern NeighborhoodConstants NeighborhoodConstants_sTheClient; // 0x510858  Wii's name

// Wii's names. The values in brackets are what UpdateConstants falls back on.
extern f32 gArchValueMultiplier; // 0x510968  (0.7)
extern int gNewFamilyStartHour;  // 0x51096C  (7)
extern f32 gPerfectFriendCount;  // 0x510970  (15)
extern f32 gHouseSizeWeight;     // 0x510974  (3)
extern int gMoneyForNewFamily;   // 0x510978  (20000)
extern f32 gYardScoreMultiplier; // 0x51097C  (0.33)

#endif
