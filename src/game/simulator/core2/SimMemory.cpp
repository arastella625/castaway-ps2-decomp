#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/RelMatrix.h"
#include "game/simulator/core2/cXPerson.h"

// Wii: SetupMatrixAndKey, a function there. The relationship's row has room for at least three values
// afterwards.
static inline void SetupMatrixAndKey(int from, int to, RelMatrix *&matrix, int &key)
{
    Neighborhood *neighborhood = GetNeighborhood();
    Neighbor *neighbor = neighborhood->FindNeighborByID(from);
    neighborhood->FindNeighborByID(to);
    matrix = neighbor->GetRelations();
    key = to;
    if (matrix->GetArraySize(key) <= 2) {
        matrix->SetArraySize(key, 3);
        matrix->GetArraySize(key);
    }
}

int ObjectModule::GetSimMemory(int from, int to, int memory)
{
    RelMatrix *matrix;
    int key;
    SetupMatrixAndKey(from, to, matrix, key);
    int value = matrix->GetValue(key, 0);
    switch (memory) {
    case 3:
        if (value < Neighbor::sRelationshipLevelMin[2])
            return 7;
        break;
    case 7:
        if (value >= Neighbor::sRelationshipLevelMin[6])
            return 7;
        break;
    }
    return 0;
}

int ObjectModule::GetDominantMemory(int from, int to, int kind)
{
    RelMatrix *matrix;
    int key;
    SetupMatrixAndKey(from, to, matrix, key);
    int value = matrix->GetValue(key, 0);
    if (value >= Neighbor::sRelationshipLevelMin[6])
        return 7;
    if (value < Neighbor::sRelationshipLevelMin[2])
        return 3;
    return -1;
}

int cXPerson::GetSimMemory(cXPerson *person, int memory)
{
    return gObjectModule->GetSimMemory(GetNeighborID(), person->GetNeighborID(), memory);
}

void cXPerson::SetSimMemory(cXPerson *person, int memory, int value)
{
    gObjectModule->SetSimMemory(GetNeighborID(), person->GetNeighborID(), memory, value);
}

int cXPerson::GetDominantMemory(cXPerson *person, int kind)
{
    return gObjectModule->GetDominantMemory(GetNeighborID(), person->GetNeighborID(), kind);
}

void ObjectModule::SetSimMemory(int from, int to, int memory, int value)
{
}
