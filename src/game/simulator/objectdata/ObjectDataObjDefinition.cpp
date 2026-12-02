#include "game/simulator/objectdata/ObjectDataObjDefinition.h"
#include "game/simulator/utility/StackString.h"

ObjectDataObjDefinition &ObjectDataObjDefinition::operator=(const ObjDefinition &definition)
{
    Reset();
    mDefinition = (ObjDefinition *)&definition;
    StackString<64> name("??????????????????");
    SetResourceName(&name);
    SetResID(definition.mResourceID);
    return *this;
}

void ObjectDataObjDefinition::SetOwnDefinition(ObjDefinition *definition)
{
    Reset();
    mDefinition = definition;
    mOwnsDefinition = definition != 0;
    StackString<64> name("????");
    SetResourceName(&name);
    SetResID(definition->mResourceID);
}

void ObjectDataObjDefinition::SetResourceName(StringBuffer *name)
{
    mName = name->c_str();
}

void ObjectDataObjDefinition::SetResID(s16 id)
{
    mResID = id;
}