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

#ifdef NON_MATCHING
// 34 words differ in place, 81 of our 100 match aligned. The logic is complete. The game keeps the
// comparison in memory twice (sp+0 and sp+0x10) and still passes it to quick_sort by value; ours
// lives in a register, so the frame is 0x20 smaller. A class the compiler won't put in a register
// (an empty array before the field) gives both slots, 6 words off, but passes an address. Tried: a
// copy constructor, a destructor, base classes, a union, const and volatile fields, and passing it
// by reference, by value and through a local.
// The original goes through one inline function more than a plain call: the order is copied twice.
static inline void SortPeople(Neighbor **first, Neighbor **last, RelationsCmp compare)
{
    eastl::quick_sort(first, last, compare);
}

// Everyone the Sim has a relationship with, in RelationsCmp's order.
void HoodManager::GetRelatedPeople(int sort, cXPerson *person, void *list)
{
    typedef eastl::vector<Neighbor *, eastl::allocator> People;
    People &people = *(People *)list;
    people.clear();
    Neighborhood *hood = GetNeighborhood();
    Neighbor *self = hood->FindNeighborByGUID(person->GetGUID());
    s16 id = 0;
    while ((id = hood->GetNextNeighborID(id)) != 0) {
        Neighbor *neighbor = hood->FindNeighborByID(id);
        if (!neighbor || neighbor == self)
            continue;
        neighbor->GetSelector()->GetGUID();
        if (self->GetRelations()->GetArraySize(neighbor->GetID()) > 0)
            people.push_back(neighbor);
    }
    if (people.size() > 1)
        SortPeople(people.begin(), people.end(), RelationsCmp(sort));
}
#endif
