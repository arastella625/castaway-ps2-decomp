// Neighbor::RelCountsAsRel, in a file of its own: the rebuild takes one jump table per file.
#include "game/simulator/core/Neighborhood.h"

bool Neighbor::RelCountsAsRel(tRelationshipType rel, tRelationshipType query)
{
    switch (query) {
    case 0:
        return true;
    case 1:
        return false;
    case 2:
        return rel == 2;
    case 3:
        return rel == 2 || rel == 3;
    case 4:
        return rel == 4;
    case 5:
        return false;
    case 6:
        return rel >= 6 && rel <= 9;
    case 7:
        return rel == 7;
    case 8:
        return rel == 8;
    case 9:
        return rel == 9;
    }
    return false;
}
