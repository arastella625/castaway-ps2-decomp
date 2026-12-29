#ifndef GAME_SIMCACHE_H
#define GAME_SIMCACHE_H

#include "common/types.h"
#include "common/eastl.h"
#include "common/EVec3.h"
#include "base/core/EThreadMutex.h"
#include "game/animation/SAnimator2.h"
#include "game/cas/SimModelTSC6.h"

// Wii: CachedSimData, a character's GUID and the model built for it.
struct CachedSimData {
    u32 mGUID;            // 0x00
    SimModelTSC6 *mModel; // 0x04

    ~CachedSimData()
    {
        mModel = 0;
        mGUID = 0;
    }
    u32 GetGUID() const { return mGUID; }
    SimModelTSC6 *GetSimModel() const { return mModel; }
    void SetSimModel(SimModelTSC6 *model)
    {
        if (mModel != model)
            mModel = model;
    }
    // After SetSimModel's body, or GCC 2.95 calls an out-of-line copy of it.
    CachedSimData(u32 guid, SimModelTSC6 *model) : mGUID(guid), mModel(0) { SetSimModel(model); }
};

// Wii: SimCache, the neighbourhood's cache of Sim models (game/unity on Wii); Neighborhood::
// GetSimCache returns it. ForceFillSimCache makes a model for each playable character. The
// inline members are functions on the Wii, with these names except the last.
class SimCache {
public:
    eastl::vector<CachedSimData, eastl::allocator> mSims; // 0x00
    EMutex mMutex;                                        // 0x10

    SimCache();                            // 0x34FFD8
    ~SimCache();                           // 0x350010
    void ClearSimCache();                  // 0x33F260
    void ClearOneSimFromCache(u32 guid);   // 0x33F358
    void TransferModelToCache(u32 guid, SimModelTSC6 *model); // 0x33F478
    // SequenceManager::StartSequence calls it where the Wii calls ForceFillSimCache.
    void ForceFillSimCache(); // 0x33F5C0

    u32 GetNumCachedSims()
    {
        EMutexLock lock((EThreadMutex *)&mMutex);
        return mSims.size();
    }
    CachedSimData *GetCachedSimFromGUID(u32 guid)
    {
        for (CachedSimData *sim = mSims.begin(); sim != mSims.end(); ++sim) {
            if (guid == sim->GetGUID())
                return sim;
        }
        return 0;
    }
    SimModelTSC6 *GetModelFromCacheByGUID(u32 guid)
    {
        CachedSimData *sim = GetCachedSimFromGUID(guid);
        if (!sim)
            return 0;
        return sim->GetSimModel();
    }
    SimModelTSC6 *GetModelFromCacheByGUIDOutOfLine(u32 guid); // 0x3500A8  the copy ESim calls
    // Under the lock, the model of the index-th cached Sim; no bounds check.
    SimModelTSC6 *GetModelFromCacheByIndex(u32 index)
    {
        EMutexLock lock((EThreadMutex *)&mMutex);
        return mSims[index].GetSimModel();
    }
    void CacheSim(u32 guid, SimModelTSC6 *model);
    // eastl's erase(position) for this element: copied one at a time, then the last destroyed.
    void Erase(CachedSimData *position)
    {
        if (position + 1 < mSims.mpEnd)
            eastl::copy(position + 1, mSims.mpEnd, position);
        mSims.pop_back();
    }
};

// Wii: CachedSimRenderer, one cached Sim's model with its own animation. 0xD0 bytes.
class CachedSimRenderer {
public:
    // The EAnimController, 0xB0 bytes here; SAnimator2.h declares only its first 0x7C.
    struct AnimData {
        EAnimController mController; // 0x00
        u8 pad_0x7c[0x34];

        EAnimController *Controller() { return &mController; }
    };

    SimModelTSC6 *mModel;         // 0x00
    AnimData mAnim;               // 0x04
    EVec3 mPosition;              // 0xb4  kDefaultSimPosition until SetSimPosition
    f32 mRotation;                // 0xc0  the angle about z that Render gives the controller
    const char *mAnimName;        // 0xc4  Name ours
    u32 mIndex;                   // 0xc8  SetIndex: which of the sequence's Sims it is
    bool mBoneRendering;          // 0xcc  the sequence gives the matrix instead. Name ours

    // Wii: a function; inlined on PS2 (CachedSimRenderManager::AddSimForRendering).
    CachedSimRenderer(SimModelTSC6 *model)
        : mModel(model), mPosition(kDefaultSimPosition), mRotation(0.0f), mAnimName(0), mIndex(0),
          mBoneRendering(false)
    {
        if (mModel)
            SetupAnimController();
    }
    static const EVec3 kDefaultSimPosition; // 0x525700

    void SetupAnimController(); // 0x350120
    void SetAnim(const char *name)
    {
        mAnimName = name;
        mAnim.Controller()->SetTrackAnim((eTrackFlags)1, name);
    }
    void SetPosition(const EVec3 &position) { mPosition = position; }
    void SetIndex(u32 index) { mIndex = index; } // Wii's name; inlined on PS2
    // Wii's names. PS2 inlines the first, and Update, into the manager's.
    inline void GetBoneOrientation(int node, EMat4 &mat);
    void Render(class ERC *erc); // 0x33F710
};
STATIC_ASSERT(CachedSimRenderer, sizeof(CachedSimRenderer) == 0xD0);

// Wii: CachedSimRenderManager (game/unity on Wii), which draws the cached Sims during a
// sequence; SequenceManager holds one at +0x20.
class CachedSimRenderManager {
public:
    enum { kNumSims = 6 };

    CachedSimRenderer *mSims[kNumSims]; // 0x00  Wii too
    bool mRenderSim[kNumSims];          // 0x18  Wii +0x18, bytes. Name ours
    bool field_0x30;                    // 0x30  Wii +0x1E, a byte

    CachedSimRenderManager();                        // 0x3501A8
    void AddSimForRendering(u32 sim);                // 0x33F840
    void SetSimRenderToggle(u32 sim, bool render);   // 0x3502D0
    void SetSimPosition(u32 sim, EVec3 position);    // 0x3502E8
    void SetSimAnimation(u32 sim, const char *name); // 0x350320
    void TurnOnBoneRendering();                      // 0x350448
    void TurnOffBoneRendering();                     // 0x350478
    void AddAllCachedSimsForRendering(); // 0x3501F0
    void TurnOffAllSims();               // 0x3502A8
    // Wii's names.
    void GetSimBoneOrientation(u32 sim, int node, EMat4 &mat); // 0x350358
    void Update();                       // 0x33F978
    void Render(class ERC *erc);         // 0x3503E0
};

#endif
