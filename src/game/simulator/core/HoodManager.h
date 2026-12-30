#ifndef GAME_SIMULATOR_CORE_HOODMANAGER_H
#define GAME_SIMULATOR_CORE_HOODMANAGER_H

class cXPerson;
class Family;

// Wii: HoodManager, who lives in which house. Only what the decompiled code calls is declared.
class HoodManager {
public:
    static void EvictFamily(int house, bool a);          // 0x32C218
    static bool MoveInFamily(int house, Family *family); // 0x34B4D0
    static void UnmarkFamilyForDeletion(int house, Family *family); // 0x32C050  Wii's name
    // The list is an eastl::vector<Neighbor *> *.
    static void GetRelatedPeople(int sort, class cXPerson *person, void *list); // 0x32D2B0
    static bool ResetToPristine(); // 0x32C878  Wii's names, both
    static bool ResetNeighbors();  // 0x32CEB0
    static bool ShouldObjectBeDeletedOnEvict(class ObjSelector *selector); // 0x34B580
};

#endif
