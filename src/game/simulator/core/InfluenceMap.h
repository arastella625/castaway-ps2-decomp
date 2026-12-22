#ifndef GAME_SIMULATOR_CORE_INFLUENCEMAP_H
#define GAME_SIMULATOR_CORE_INFLUENCEMAP_H

class cXObject;

// Wii: InfluenceMap, cFixedWorld's. Its fields aren't laid out.
class InfluenceMap {
public:
    ~InfluenceMap();                       // 0x34BFE0
    void AddObjectToMap(cXObject *object); // 0x32EEA0
    void RemoveAll();                      // 0x34C0B0
};

#endif
