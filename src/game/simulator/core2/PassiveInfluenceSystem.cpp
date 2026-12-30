#include "game/simulator/core/PassiveInfluenceSystem.h"

#include "game/simulator/core2/PassiveInfluenceMap.h"
#include "game/simulator/core2/PassiveInfluencePerson.h"
#include "game/simulator/core2/cXPerson.h"

typedef eastl::list<PassiveInfluencePerson *, eastl::allocator> PersonList;

int PassiveInfluenceSystem::SetSkillNameID(cXObject *object, const AnimRef *anim)
{
    PersonList::iterator i;
    for (i = mPeople.begin(); i != mPeople.end(); i++) {
        if ((*i)->mObject == object)
            break;
    }
    if (i == mPeople.end())
        return 0;
    (*i)->mSkillName = anim;
    return 1;
}

// An item in a Sim's hands can spare everyone, or only the Sim that holds it.
int PassiveInfluenceSystem::ShouldItemAffectPerson(PassiveInfluenceItem *item, cXPerson *person)
{
    if (item->GetType() != 0)
        return 0;
    cXObject *object = item->GetObject();
    if (object->GetData(0x22) != 0)
        return 0;
    if (object->IsContained()) {
        cXObject *holder = object->GetContainer();
        if (holder) {
            if (holder->GetPerson()) {
                if (((PassiveInfluencePerson *)item)->NoEffectWhenHeld())
                    return 0;
                else if (((PassiveInfluencePerson *)item)->NoEffectToHolder() && person->GetID() == holder->GetID())
                    return 0;
            }
        } else
            return 0;
    }
    return 1;
}

void PassiveInfluenceSystem::FlushSystem()
{
    if (s_passiveInfluenceSystem == this) {
        if (PassiveInfluenceMap::s_passiveInfluenceMap)
            PassiveInfluenceMap::s_passiveInfluenceMap->EmptyMap();
    }
}

PassiveInfluenceSystem::~PassiveInfluenceSystem()
{
    if (s_passiveInfluenceSystem == this) {
        s_passiveInfluenceSystem = 0;
        if (PassiveInfluenceMap::s_passiveInfluenceMap)
            PassiveInfluenceMap::s_passiveInfluenceMap->EmptyMap();
    }
}
