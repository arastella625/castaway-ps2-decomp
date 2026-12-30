#include "game/simulator/core/AnimTable.h"
#include "game/simulator/core/ObjSelectorInline.h"
#include "game/simulator/core2/cXPerson.h"
#include "engine/resource/ERSocialAnimationSet.h"
#include "engine/manager/ESocialAnimationSetManager.h"

// Wii: sTables, the tables of standard clips. 0 to 4 are the kinds of person (StdAnimTables.cpp).
extern AnimTable **sStdAnimTables;

// 1, or -1 for a missing clip when there is a person to report it for.
long GetPersonStockAnimRef(cXPerson *person, int anim, const AnimRef *&ref)
{
    ref = sStdAnimTables[5]->GetEntry(anim);
    if (person && ref == 0) {
        person->SetError(0x42);
        person->Error(0x42);
        return -1;
    }
    return 1;
}

long GetGlobalAnimRef(cXPerson *person, int anim, const AnimRef *&ref)
{
    ref = sStdAnimTables[6]->GetEntry(anim);
    if (person && ref == 0) {
        person->SetError(0x42);
        person->Error(0x42);
        return -1;
    }
    return 1;
}

long GetObjectAnimRefPassiveInfluence(cXObject *object, int anim, const AnimRef *&ref)
{
    AnimTable *table = object->mSelector->GetAnimTable(0);
    ref = 0;
    if (table)
        ref = table->GetEntry(anim);
    if (ref == 0)
        return -1;
    return 1;
}

// Wii's name. The tables from 7 on are one for each kind of Sim, for skills no object owns.
AnimTable *GetMiscSkillTableForType(PersistentData::tSimType type)
{
    if ((u32)type >= 6)
        return sStdAnimTables[7];
    return sStdAnimTables[7 + type];
}

static inline int GetSimTypeInline(cXPerson *person)
{
    if (person->GetNeighbor())
        return person->GetNeighbor()->GetSimType();
    return 0;
}

static inline bool IsPetInline(cXPerson *person)
{
    if (person->GetNeighbor())
        return person->GetNeighbor()->IsPet();
    return 0;
}

// Wii: ReportMissingAnimation, which here only raises the error.
static inline void ReportMissingAnimation(cXPerson *person)
{
    person->SetError(0x42);
    person->Error(0x42);
}

// A kind 4 Sim (a small dog) without the clip uses the one of kind 3, mirrored is then set.
long GetMiscAnimRef(cXPerson *person, int anim, const AnimRef *&ref, bool &mirrored)
{
    AnimTable *table = GetMiscSkillTableForType((PersistentData::tSimType)GetSimTypeInline(person));
    ref = 0;
    if (table)
        ref = table->GetEntry(anim);
    if (ref == 0 && IsPetInline(person)) {
        switch (GetSimTypeInline(person)) {
        case 4:
            table = GetMiscSkillTableForType((PersistentData::tSimType)3);
            if (table) {
                ref = table->GetEntry(anim);
                mirrored = true;
                if (ref)
                    return 1;
            }
            break;
        }
    }
    if (person && ref == 0) {
        ReportMissingAnimation(person);
        return -1;
    }
    return 1;
}

extern ESocialAnimationSetManager g_socialanimationsetman; // 0x58F448
extern Interaction s_emptyCurrentInteraction;

static inline Interaction *GetCurrentActionInline(cXPerson *person)
{
    if (person->field_0x538)
        return person->mActionQueue.At(0);
    else
        return &s_emptyCurrentInteraction;
}

// With `social` set, a clip of the object that the person's action is on, for two Sims: the
// table names a set, which has one clip for each pair of kinds. Otherwise the object's table for
// this kind of Sim, then its semi-global table.
long GetObjectAnimRef(cXObject *object, cXPerson *person, int anim, bool social, const AnimRef *&ref, bool &mirrored)
{
    AnimTable *table = 0;
    mirrored = false;
    if (social && GetCurrentActionInline(person)->GetStackObjectOutOfLine() == object) {
        cXObject *icon = GetCurrentActionInline(person)->GetIconObject();
        ERSocialAnimationSet *set = 0;
        if (icon && icon->IsPerson()) {
            cXPerson *other = icon->GetPerson();
            if (other) {
                table = object->mSelector->GetAnimTable(5);
                if (table) {
                    ref = table->GetEntry(anim);
                    if (ref) {
                        set = (ERSocialAnimationSet *)g_socialanimationsetman.GetRef(*(const u32 *)ref);
                        if (set) {
                            int count = set->mAnimations.size();
                            int type = GetSimTypeInline(person);
                            u32 pair = type * 8 + GetSimTypeInline(other);
                            for (int i = 0; i < count; i++) {
                                if (set->mAnimations[i].field_0x0 == (u8)pair) {
                                    ref = (const AnimRef *)&set->mAnimations[i].field_0x4;
                                    return 1;
                                }
                            }
                        }
                    }
                }
            }
        }
        if (set == 0 || ref == 0) {
            ReportMissingAnimation(person);
            return -1;
        }
    }
    ObjSelector *selector = object->mSelector;
    table = selector->GetAnimTableForSimType((PersistentData::tSimType)GetSimTypeInline(person));
    ref = 0;
    if (table)
        ref = table->GetEntry(anim);
    if (ref == 0) {
        switch (GetSimTypeInline(person)) {
        case 4:
            table = object->mSelector->GetAnimTableForSimType((PersistentData::tSimType)3);
            if (table) {
                ref = table->GetEntry(anim);
                mirrored = true;
                if (ref)
                    return 1;
            }
            break;
        }
        selector = object->mSelector;
        table = selector->GetSemiAnimTableForSimType((PersistentData::tSimType)GetSimTypeInline(person));
        if (table) {
            ref = table->GetEntry(anim);
            if (ref == 0 && GetSimTypeInline(person) == 4) {
                table = object->mSelector->GetSemiAnimTableForSimType((PersistentData::tSimType)3);
                if (table) {
                    ref = table->GetEntry(anim);
                    mirrored = true;
                    if (ref)
                        return 1;
                }
            }
        }
    }
    if (ref == 0) {
        ReportMissingAnimation(person);
        return -1;
    }
    return 1;
}
