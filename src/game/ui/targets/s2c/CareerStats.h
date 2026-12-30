#ifndef GAME_UI_TARGETS_S2C_CAREERSTATS_H
#define GAME_UI_TARGETS_S2C_CAREERSTATS_H

#pragma interface

// Wii's names: free functions of the s2c unity file, after PCTTarget. The selected family's
// statistics 11 to 20 are the ten careers' highest levels, 0 to 9.
int GetMaxedCareers();          // 0x2C02D8, how many are at 9; -1 without a family
int GetFamilyTotalPromotions(); // 0x2C0370, their sum, at most 90
// What the statistics page shows each out of.
int GetMaxedCareersPossible();          // 0x2C0400, 10
int GetFamilyTotalPromotionsPossible(); // 0x2C0408, 90

#endif
