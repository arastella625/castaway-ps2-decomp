#include "engine/manager/EResourceManagerInline.h"
#include "game/simulator/objectdata/EdithTreeSet.h"
#include "engine/resource/EResourceAlloc.h"

// The destructor is the key function, so the vtable is emitted here.
EEdithTreeSetMan::~EEdithTreeSetMan()
{
}

EAHeap *EEdithTreeSetMan::GetHeap()
{
    return ResourceHeap();
}

bool EEdithTreeSetMan::CanCache(EResource *resource)
{
    return true;
}

EResource *EEdithTreeSetMan::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    EREdithTreeSet *resource = new EREdithTreeSet;
    resource->field_0x8 = flags;
    resource->Load(file, id);
    return resource;
}
