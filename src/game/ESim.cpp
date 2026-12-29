#include "game/animation/SAnimator2.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/SimModelTSC6.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/cXPerson.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/manager/EModelManager.h"
#include "game/level/EResource.h"
#include "common/StringFunctions.h"
#include "engine/core/EApp.h"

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

extern u32 _framecount; // 0x49FDB8

bool ESim::IsPet()
{
    return mPerson->IsPet();
}

void ESim::DoAnimation()
{
    if (mModelLoaded && mPerson->IsInWorldOutOfLine())
        mAnimController.Compute(mOrient, _framecount);
}

// Starts building the skin only when nothing else waits and no animation is pending.
bool ESim::CreateSkinAsync()
{
    if (HasQueuedOperation())
        return false;
    if (mPendingAnim != -1)
        return false;
    mPendingAnim = 0;
    mChangingSuit = 1;
    return true;
}

void ESim::tProcessCommand(u32 cmd)
{
    switch (cmd) {
    case 0:
        InitModel();
        break;
    case 1:
        ChangeClothing();
        break;
    }
}

void ESim::UpdateQueuedOperation()
{
    _pApp->IsCallingThread();
    if (mQueuedOperation && field_0x76c <= 0)
        mQueuedOperation = 0;
}

// Builds the model with its new clothes, then keeps the skin colour in the neighbour's data.
void ESim::ChangeClothing()
{
    mSimModel->ChangeClothing(false, false); // Wii +0x6F0
    CasSimDescription *description = (CasSimDescription *)mPerson->GetSelector()->mSimDescription;
    if (description) {
        Neighbor *neighbor = mPerson->mNeighbor;
        neighbor->SetNeighborPersonData(0x26, description->GetSkinColor());
    }
}

int ESim::HasQueuedOperation() const
{
    if (field_0x76c > 0)
        return 1;
    return mQueuedOperation;
}

void ESim::DrawSim(bool draw)
{
    mDrawSim = mPerson->IsInvisible() ? false : draw;
}
