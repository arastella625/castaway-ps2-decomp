#ifndef GAME_GAMEDATASTOREINLINE_H
#define GAME_GAMEDATASTOREINLINE_H

// Wii: functions of ENeighborhoodCustomChar and GameData, inlined on PS2 where a created family
// is stored (GameData::StoreCreateAFamilyDataNewGame and StoreCreateAFamilyDataExistingGame).

#include "game/GameData.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NeighborhoodCustomChar.h"

class ETexture;
class Family;
class StringBuffer2;

// Wii: the accessors of the words at 0x20: the thumbnail, the GUID, the neighbour's id, the family
// and the lot the Sim starts on.
static inline ETexture *ThumbnailTexture(const ENeighborhoodCustomChar *character)
{
    return (ETexture *)character->field_0x20[0];
}
static inline int CharacterGUID(const ENeighborhoodCustomChar *character) { return character->field_0x20[1]; }
static inline void SetGUID(ENeighborhoodCustomChar *character, int guid) { character->field_0x20[1] = guid; }
static inline void SetNeighborID(ENeighborhoodCustomChar *character, int id) { character->field_0x20[2] = id; }
static inline Family *CharacterFamily(const ENeighborhoodCustomChar *character)
{
    return (Family *)character->field_0x20[3];
}
static inline void SetFamily(ENeighborhoodCustomChar *character, Family *family)
{
    character->field_0x20[3] = (u32)family;
}
static inline int StartingLot(const ENeighborhoodCustomChar *character) { return character->field_0x20[4]; }
static inline void SetStartingLot(ENeighborhoodCustomChar *character, int lot) { character->field_0x20[4] = lot; }

static inline void SetNeighborData(ENeighborhoodCustomChar *character, int index, s16 value)
{
    character->mPersonData[index] = value;
}

// The family's name follows the six slots.
static inline const StringBuffer2 *FamilyName(const ENeighborhoodCustomChar *characters)
{
    return *(const StringBuffer2 *const *)&characters[6];
}

// Wii: GameData::CreateAFamilyAddFamilyMember. Returns the new neighbour's GUID.
static inline int AddFamilyMember(Family *family, bool a)
{
    Neighbor *neighbor = 0;
    GetNeighborhood()->AddNewCharacter(&neighbor, a);
    GetNeighborhood()->AddToFamily(neighbor, family);
    neighbor->SetNeighborPersonData(0x25, 0x1b);
    return neighbor->GetGUID();
}

#endif
