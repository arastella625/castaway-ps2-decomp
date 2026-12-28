#ifndef GAME_SIMULATOR_CORE_PERSISTENTDATA_H
#define GAME_SIMULATOR_CORE_PERSISTENTDATA_H

// Wii: PersistentData::tSimType, person data 0x2C (Neighbor::GetSimType has the values).
class PersistentData {
public:
    enum tSimType {
        kSimTypeHuman = 0
    };
};

#endif
