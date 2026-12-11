#ifndef ENGINE_EFFECTS_EFFECTSMANAGER_H
#define ENGINE_EFFECTS_EFFECTSMANAGER_H

namespace Effects {

// Wii: Effects::EffectsManager. Only what ChangeHouseUnloadHouse::Reset calls.
class EffectsManager {
public:
    static EffectsManager *GetSingleton(); // 0x3E6F58
    void DeleteAll();                      // 0x3E6FE8
};

} // namespace Effects

#endif
