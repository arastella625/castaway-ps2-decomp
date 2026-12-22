#include "game/simulator/core/PassiveInfluenceSystem.h"

#include "game/simulator/core2/PassiveInfluencePerson.h"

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
