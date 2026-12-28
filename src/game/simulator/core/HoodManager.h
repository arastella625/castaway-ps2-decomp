#ifndef GAME_SIMULATOR_CORE_HOODMANAGER_H
#define GAME_SIMULATOR_CORE_HOODMANAGER_H

class cXPerson;
class Family;

// Wii: HoodManager, who lives in which house. Only what the decompiled code calls is declared.
class HoodManager {
public:
    static void EvictFamily(int house, bool a);          // 0x32C218
    static void MoveInFamily(int house, Family *family); // 0x34B4D0
    // Wii's name and types: fills a vector<Neighbor *>.
    static void GetRelatedPeople(int kind, cXPerson *person, void *people); // 0x32D2B0
};

#endif
