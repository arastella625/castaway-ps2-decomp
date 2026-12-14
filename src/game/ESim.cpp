#include "game/animation/SAnimator2.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/cXPerson.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/manager/EModelManager.h"
#include "game/level/EResource.h"
#include "common/StringFunctions.h"

// Wii: a service NPC's Sim drops its own dataset (named from the person's GUID) and takes
// the NPC's model instead.
void ESim::InitServiceNPC(const Sim::NPC *npc)
{
    if (!npc->mModelId)
        return;
    char name[32];
    Sprintf(name, "sim_%08X", mPerson->GetSelector()->GetGUID());
    u32 id = EResourceManager::CalcId(name, true);
    if (_datasetman.IsValid(id)) {
        EResource *resource = _datasetman.EResourceManager::AddRef(id, 0, 0);
        if (resource)
            _datasetman.DelRef(resource, 0);
    }
    if (mNPCModel) {
        mNPCModel->DelRef();
        mNPCModel = 0;
    }
    mNPCModel = _modelman.AddRef(npc->mModelId, 0, 0);
}
