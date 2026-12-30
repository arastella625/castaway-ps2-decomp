#include "common/EGlobal.h"
#include "common/eastl.h"
#include "game/GameData.h"
#include "game/simulator/core/HoodManager.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/RelMatrix.h"
#include "game/simulator/core2/cXPerson.h"

// Wii: RelationsCmp, the order of the relationship panel: the selected family first, then the
// people who are on the lot, then by how well the selected Sim knows them.
class RelationsCmp {
public:
    int mSort; // 0x0  the order asked for, which operator() ignores. Name ours

    RelationsCmp(int sort) : mSort(sort) {}
    bool operator()(Neighbor *a, Neighbor *b) const;
};

bool RelationsCmp::operator()(Neighbor *a, Neighbor *b) const
{
    if (!a || !b)
        return true;
    bool aFirst = false;
    bool bFirst = false;
    bool aSelected = false;
    bool bSelected = false;
    if (a->GetFamily())
        aSelected = a->GetFamily()->GetNumber() == _gd.GetSelectedFamily();
    if (b->GetFamily())
        bSelected = b->GetFamily()->GetNumber() == _gd.GetSelectedFamily();
    GetObjectModule()->GetPersonByGUID(a->GetGUID());
    GetObjectModule()->GetPersonByGUID(b->GetGUID());
    if (aSelected)
        aFirst = true;
    if (bSelected)
        bFirst = true;
    if (aFirst && !bFirst)
        return true;
    if (bFirst && !aFirst)
        return false;
    bool aHere = GetObjectModule()->GetPersonByGUID(a->GetGUID()) != 0;
    bool bHere = GetObjectModule()->GetPersonByGUID(b->GetGUID()) != 0;
    if (aHere && !bHere)
        return true;
    if (bHere && !aHere)
        return false;
    Neighbor *selected = GetNeighborhood()->FindNeighborByGUID(_globals.mPlayerPerson->GetGUID());
    int aScore;
    int bScore;
    if (!selected->GetRelationship(a, aScore))
        aScore = 0;
    if (!selected->GetRelationship(b, bScore))
        bScore = 0;
    if (aScore > bScore)
        return true;
    if (aScore < bScore)
        return false;
    return a < b;
}
