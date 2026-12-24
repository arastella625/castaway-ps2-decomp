#include "game/animation/SAnimator2.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/AnimTable.h"
#include "game/simulator/core2/cXPerson.h"

// Wii: sTables, the tables of standard clips. The kinds' names are ours.
enum { kTableAny = 0, kTableMale = 1, kTableFemale = 2, kTableChimp = 3, kTableBoar = 4 };
extern AnimTable **sStdAnimTables;

// The clip a chimp or a boar gets when its table has none.
extern AnimRef sDefaultAnim;

static inline bool IsPetInline(cXPerson *person)
{
    if (person->GetNeighbor())
        return person->GetNeighbor()->IsPet();
    return 0;
}

static inline int GetSimTypeInline(cXPerson *person)
{
    if (person->GetNeighbor())
        return person->GetNeighbor()->GetSimType();
    return 0;
}

// Wii's name: a cat's, a dog's and a third kind's, all gone from this game.
static inline AnimTable *GetStdPetTable(int type)
{
    switch (type) {
    case 2:
        return 0;
    case 3:
        return 0;
    case 4:
        return 0;
    }
    return 0;
}

static inline bool IsBoarInline(cXPerson *person)
{
    if (person->GetSimDescription())
        return 0;
    if (person->GetServiceNPC()->mType == 5)
        return 1;
    if (person->GetNeighbor())
        return person->GetNeighbor()->IsBoar();
    return 0;
}

static inline bool IsMaleTwin(cXPerson *person)
{
    if (person->GetSimDescription())
        return ((CasSimDescription *)person->GetSimDescription())->GetFlag(0);
    return person->GetServiceNPC()->mGender == 0;
}

// The Sim's own clip for an index: a man's or a woman's table falls back on the shared one, a chimp's and a boar's
// on one clip each. The pets have no table left here, so they get none. Never mirrored.
int GetStdAnimRef(cXPerson *person, StdAnimIdx index, const AnimRef *&ref, bool &mirrored)
{
    mirrored = false;
    ref = 0;
    if (IsPetInline(person)) {
        AnimTable *table = GetStdPetTable(GetSimTypeInline(person));
        if (table)
            ref = table->GetEntry(index);
        if (ref == 0) {
            switch (GetSimTypeInline(person)) {
            case 4:
                return 0;
            case 3:
                return 0;
            case 2:
                return 0;
            }
        }
    }
    if (person->IsChimp()) {
        AnimTable *table = sStdAnimTables[kTableChimp];
        if (table) {
            ref = table->GetEntry(index);
            if (ref)
                return 1;
        }
        sDefaultAnim.mId = 0x61A944FE;
        ref = &sDefaultAnim;
        return 1;
    }
    if (IsBoarInline(person)) {
        AnimTable *table = sStdAnimTables[kTableBoar];
        if (table) {
            ref = table->GetEntry(index);
            if (ref)
                return 1;
        }
        sDefaultAnim.mId = 0x1C230D0C;
        ref = &sDefaultAnim;
        return 1;
    }
    if (ref == 0)
        ref = sStdAnimTables[kTableMale + !IsMaleTwin(person)]->GetEntry(index);
    if (ref == 0)
        ref = sStdAnimTables[kTableAny]->GetEntry(index);
    return 1;
}
