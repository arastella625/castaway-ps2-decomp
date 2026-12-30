// Neighbor::CountRelationshipsOfType, in a file of its own: the rebuild takes one jump table per
// file, and RelCountsAsRel is inlined here.
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/RelMatrix.h"

// Wii: RelCountsAsRel, whether a level counts as a relationship of a type: 0 is anyone, 2 to 4
// and 7 to 9 that level (3 takes 2 as well), 6 the friends, 6 to 9, and 1 and 5 nobody.
static inline bool CountsAsRel(int level, int type)
{
    switch (type) {
    case 0:
        return true;
    case 1:
        return false;
    case 2:
        return level == 2;
    case 3:
        return level == 2 || level == 3;
    case 4:
        return level == 4;
    case 5:
        return false;
    case 6:
        return level >= 6 && level <= 9;
    case 7:
        return level == 7;
    case 8:
        return level == 8;
    case 9:
        return level == 9;
    }
    return false;
}

// Wii: Neighbor::IsCharacter.
static inline bool IsCharacterOf(Neighbor *neighbor)
{
    return neighbor->mSelector && neighbor->mSelector->FromUserObject();
}

// 0x202120. How many of this one's relationships are of a type; with charactersOnly, only those
// with someone made from a character.
int Neighbor::CountRelationshipsOfType(int type, bool charactersOnly) const
{
    int count = 0;
    RelMatrix *relations = mRelations;
    int keys = relations->CountKeys();
    for (int i = 0; i < keys; i++) {
        int id = relations->GetNthKey(i);
        int size = relations->GetArraySize(id);
        int flags = 0;
        if (size > 2)
            flags = relations->GetValue(id, 2);
        if (size > 0) {
            if (CountsAsRel(CalculateRelationshipLevel(relations->GetValue(id, 0), flags), type)) {
                if (charactersOnly) {
                    if (IsCharacterOf(GetNeighborhood()->FindNeighborByID((s16)id)))
                        count++;
                } else {
                    count++;
                }
            }
        }
    }
    return count;
}
