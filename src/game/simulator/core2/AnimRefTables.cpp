#include "game/simulator/core/AnimTable.h"
#include "game/simulator/core2/cXPerson.h"

// Wii: sTables, the tables of standard clips. 0 to 4 are the kinds of person (StdAnimTables.cpp).
extern AnimTable **sStdAnimTables;

// 1, or -1 for a missing clip when there is a person to report it for.
int GetPersonStockAnimRef(cXPerson *person, int anim, const AnimRef *&ref)
{
    ref = sStdAnimTables[5]->GetEntry(anim);
    if (person && ref == 0) {
        person->SetError(0x42);
        person->Error(0x42);
        return -1;
    }
    return 1;
}

int GetGlobalAnimRef(cXPerson *person, int anim, const AnimRef *&ref)
{
    ref = sStdAnimTables[6]->GetEntry(anim);
    if (person && ref == 0) {
        person->SetError(0x42);
        person->Error(0x42);
        return -1;
    }
    return 1;
}

// Wii: ObjSelector::GetAnimTable(tNewAnimTableIndex), loaded on first use.
static inline AnimTable *GetAnimTable(ObjSelector *selector, int index)
{
    if (selector->mAnimTables[index] == 0) {
        selector->mAnimTables[index] = AnimTable::CreateInstance();
        if (selector->mAnimTables[index]->Load(selector->mNamespaceID, 0x81 + index)) {
            AnimTable::DestroyInstanceOutOfLine(selector->mAnimTables[index]);
            selector->mAnimTables[index] = 0;
        }
    }
    return selector->mAnimTables[index];
}

int GetObjectAnimRefPassiveInfluence(cXObject *object, int anim, const AnimRef *&ref)
{
    AnimTable *table = GetAnimTable(object->mSelector, 0);
    ref = 0;
    if (table)
        ref = table->GetEntry(anim);
    if (ref == 0)
        return -1;
    return 1;
}
