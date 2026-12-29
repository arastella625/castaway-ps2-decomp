// SimCache and the renderers that draw its Sims during a sequence. On the Wii they are part of
// game/unity.
#include "game/SimCache.h"
#include "common/EASTLVector.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"

VECTOR_INSERT(CachedSimData, eastl::InlineAllocate, eastl::ElementCopy)

inline void SimCache::CacheSim(u32 guid, SimModelTSC6 *model)
{
    CachedSimData sim(guid, model);
    mSims.push_back(sim);
}

SimCache::SimCache() : mSims(eastl::allocator())
{
}

SimCache::~SimCache()
{
    ClearSimCache();
}

void SimCache::ClearSimCache()
{
    EMutexLock lock((EThreadMutex *)&mMutex);
    for (CachedSimData *sim = mSims.begin(); sim != mSims.end(); ++sim) {
        SimModelTSC6 *model = sim->GetSimModel();
        sim->SetSimModel(0);
        delete model;
    }
    mSims.erase(mSims.begin(), mSims.end());
}

void SimCache::ClearOneSimFromCache(u32 guid)
{
    EMutexLock lock((EThreadMutex *)&mMutex);
    bool found = false;
    for (CachedSimData *sim = mSims.begin(); !found && sim != mSims.end(); ++sim) {
        if (guid == sim->GetGUID()) {
            SimModelTSC6 *model = sim->GetSimModel();
            sim->SetSimModel(0);
            delete model;
            Erase(sim);
            found = true;
        }
    }
}

void SimCache::TransferModelToCache(u32 guid, SimModelTSC6 *model)
{
    EMutexLock lock((EThreadMutex *)&mMutex);
    if ((int)mSims.size() > 0) {
        CachedSimData *sim = GetCachedSimFromGUID(guid);
        if (sim)
            sim->SetSimModel(model);
        else
            CacheSim(guid, model);
    } else {
        CacheSim(guid, model);
    }
}

void SimCache::ForceFillSimCache()
{
    eastl::vector<Neighbor *, eastl::allocator> &neighbors = GetNeighborhood()->mNeighbors;
    for (Neighbor **it = neighbors.begin(); it != neighbors.end(); ++it) {
        Neighbor *neighbor = *it;
        if (neighbor && neighbor->IsCharacter()) {
            int family = neighbor->GetFamily()->GetNumber();
            if (family >= 1 && family <= 7 && !GetModelFromCacheByGUID(neighbor->GetGUID())) {
                SimModelTSC6 *model = new SimModelTSC6;
                model->Init((CasSimDescription *)neighbor->GetSelector()->mSimDescription, false);
                TransferModelToCache(neighbor->GetGUID(), model);
            }
        }
    }
}

void CachedSimRenderer::SetupAnimController()
{
    AnimData &anim = mAnim;
    anim.mController.mModelScale = 1.0f / 4096.0f;
    *(f32 *)((u8 *)&anim + 0x5c) = 1.0f; // inside the controller's unnamed words
    anim.Controller()->Init(0x1FB80AF4, (eAnimatedObjectType)0, 0);
    anim.Controller()->SetTrackAnim((eTrackFlags)1, 0xC00A15D1, -1, -1.0f, 0);
}

CachedSimRenderManager::CachedSimRenderManager()
{
    field_0x30 = false;
    for (int i = 0; i < kNumSims; i++) {
        mSims[i] = 0;
        mRenderSim[i] = false;
    }
}

// A new renderer for the cached Sim at index sim, replacing the old one, which stops being drawn.
void CachedSimRenderManager::AddSimForRendering(u32 sim)
{
    if (mSims[sim]) {
        delete mSims[sim];
        mSims[sim] = 0;
        mRenderSim[sim] = false;
    }
    SimModelTSC6 *model = GetNeighborhood()->GetSimCache()->GetModelFromCacheByIndex(sim);
    mSims[sim] = new CachedSimRenderer(model);
    mSims[sim]->mIndex = sim;
}

void CachedSimRenderManager::AddAllCachedSimsForRendering()
{
    u32 count = GetNeighborhood()->GetSimCache()->GetNumCachedSims();
    for (u32 i = 0; i < count; i++)
        AddSimForRendering(i);
}

void CachedSimRenderManager::TurnOffAllSims()
{
    for (int i = 0; i < kNumSims; i++)
        mRenderSim[i] = false;
}

void CachedSimRenderManager::SetSimRenderToggle(u32 sim, bool render)
{
    mRenderSim[sim] = render;
}

void CachedSimRenderManager::SetSimPosition(u32 sim, EVec3 position)
{
    if (mSims[sim])
        mSims[sim]->SetPosition(position);
}

void CachedSimRenderManager::SetSimAnimation(u32 sim, const char *name)
{
    if (mSims[sim])
        mSims[sim]->SetAnim(name);
}

void CachedSimRenderManager::TurnOnBoneRendering()
{
    for (int i = 0; i < kNumSims; i++) {
        if (mSims[i])
            mSims[i]->mBoneRendering = true;
    }
}

void CachedSimRenderManager::TurnOffBoneRendering()
{
    for (int i = 0; i < kNumSims; i++) {
        if (mSims[i])
            mSims[i]->mBoneRendering = false;
    }
}

SimModelTSC6 *SimCache::GetModelFromCacheByGUIDOutOfLine(u32 guid)
{
    CachedSimData *sim = GetCachedSimFromGUID(guid);
    SimModelTSC6 *model;
    if (sim)
        model = sim->GetSimModel();
    else
        model = 0;
    return model;
}
