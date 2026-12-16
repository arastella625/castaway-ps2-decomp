#ifndef ENGINE_EFFECTS_EFFECTSMANAGER_H
#define ENGINE_EFFECTS_EFFECTSMANAGER_H

namespace Effects {

// Wii: Effects::EffectsManager. Only what ChangeHouseUnloadHouse::Reset calls.
class EffectsManager {
public:
    static EffectsManager *GetSingleton(); // 0x3E6F58
    void DeleteAll();                      // 0x3E6FE8
};

// Both are false when there was nothing to do.
bool InitializeEffectsSystem();  // 0x3E6EC8
bool ShutdownEffectsSystem();    // 0x3E6F18
void PreComputeRand32Table();    // 0x3E92B8
void SetSeed2(int seed);         // 0x3E9338

} // namespace Effects

#endif
