#ifndef ENGINE_GRAPHICS_PSYSTEM_H
#define ENGINE_GRAPHICS_PSYSTEM_H

// The particle systems, a C library on Wii too. Only what ChangeHouseUnloadHouse::Reset calls.
extern "C" {
struct PSystem;
void PSystemIsEmpty(PSystem *system); // 0x40BC78
void PSystemClean(PSystem *system);   // 0x40BBD8
}

// Wii's names for the three.
extern PSystem *g_pParticleSystem;        // 0x582058
extern PSystem *g_pParticleWeatherSystem; // 0x58205C
extern PSystem *g_pParticleModelSystem;   // 0x582060

#endif
