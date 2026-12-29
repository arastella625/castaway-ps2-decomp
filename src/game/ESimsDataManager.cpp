#include "game/ESimsDataManager.h"
#include "base/core/EFile.h"
#include "base/core/EThreadMutex.h"
#include "base/ngc/ESemaphore.h"
#include "game/simulator/utility/BString.h"
#include "common/ERQuickdata.h"
#include "common/ReconBuffer.h"
#include "engine/manager/EDatasetManager.h"
#include "engine/resource/EResourceLoader.h"
#include "game/animation/SAnimator2.h"
#include "game/cas/CasSimRenderer.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/core2/ReconObject.h"

typedef eastl::vector<u32, eastl::allocator> ResIDs;
typedef eastl::vector<ObjSelector *, eastl::allocator> Selectors;

void collectResInfoForSel(ObjSelector *selector, ResIDs &ids); // 0x3168B8

// Two fields of an object's definition, the words ObjSelector::GetDefinition returns. Names ours.
struct MultiTileDefinition {
    u8 pad_0x0[0x14];
    s16 mMasterID; // 0x14  shared by the parts of a multi-tile object
    u8 pad_0x16[0xaa];
    int mLead;     // 0xc0  set for the part that has the resources
};

inline MultiTileDefinition *GetPart(ObjSelector *selector)
{
    return (MultiTileDefinition *)selector->GetDefinition();
}

// The resources of an object type, or of every part of a multi-tile object's lead.
void collectResInfoForMultSel(ObjSelector *selector, ResIDs &ids, Selectors *selectors)
{
    if (GetPart(selector)->mLead == 0) {
        ObjectFolder *folder = GetObjectFolder();
        int type = GetPart(selector)->mMasterID;
        ObjSelector *other = folder->GetNextSelector(0);
        while (other) {
            if (GetPart(other)->mMasterID == type && GetPart(other)->mLead != 0) {
                if (other->TestFromSameFile(selector)) {
                    collectResInfoForSel(other, ids);
                    if (selectors)
                        selectors->push_back(other);
                }
            }
            other = folder->GetNextSelector(other);
        }
    } else {
        collectResInfoForSel(selector, ids);
        if (selectors)
            selectors->push_back(selector);
    }
}

// Wii: ERQuickdata::GetRowName<T>, a template there.
static inline const char *GetRowName(ERQuickdata *data, const void *row)
{
    u32 index;
    const ERQTable *table = data->findRow(row, &index);
    if (table && table->field_0x8)
        return table->field_0x8[index];
    return 0;
}

// Wii: isResInList, a function there.
static inline bool isResInList(ResIDs &ids, u32 id)
{
    bool found = false;
    int count = ids.size();
    for (int i = 0; i < count; i++) {
        if (ids[i] == id) {
            found = true;
            break;
        }
    }
    return found;
}

// The id of the resource named as the row of the object's file, once.
void collectResInfoForSel(ObjSelector *selector, ResIDs &ids)
{
    ERQuickdata *data = (ERQuickdata *)_quickdataman.GetRef(0x0C33DB41);
    if (data) {
        const void *row = selector->mResFileData;
        if (row) {
            const char *name = GetRowName(data, row);
            if (name) {
                u32 id = EResourceManager::CalcId(name, true);
                if (!isResInList(ids, id))
                    ids.push_back(id);
            }
        }
    }
}

#ifdef NON_MATCHING
// 6 of 27 words differ: the game stores both zeros before it loads the first id, this version
// just before the first call and in its delay slot. Tried: the zeros in one chained statement, a
// reference and a pointer to the manager, int and volatile offsets, an array and a struct.
bool ESimsDataManager::compareID(const u32 &a, const u32 &b)
{
    u32 offsetA = 0;
    u32 sizeA;
    u32 offsetB = 0;
    u32 sizeB;
    _datasetman.LookupId(a, offsetA, sizeA);
    _datasetman.LookupId(b, offsetB, sizeB);
    return offsetA < offsetB;
}
#endif

// Wii: addRefList, in archive order. It counts what is loaded when asked to.
inline void addRefList(ResIDs &ids, int *loaded)
{
    int count = ids.size();
    if (count) {
        eastl::quick_sort(ids.begin(), ids.end(), ESimsDataManager::compareID);
        for (int i = 0; i < count; i++) {
            _datasetman.EResourceManager::AddRef(ids[i], 0, 0);
            if (loaded)
                ++*loaded;
        }
    }
}

// Wii: delRefList.
inline void delRefList(ResIDs &ids)
{
    int count = ids.size();
    for (int i = 0; i < count; i++)
        _datasetman.EResourceManager::DelRef(ids[i], 0);
}

void ObjectSaveTypeTable2::DoStream(ReconBuffer *buffer, int version)
{
    BString name;
    int guid;
    int a = 0;
    int b = 0;
    s16 c;
    s16 d;
    ObjectFolder *folder = GetObjectFolder();
    buffer->Recon32(&guid, 1);
    while (guid) {
        if (version > 0) {
            buffer->Recon32(&a, 1);
            buffer->Recon32(&b, 1);
        }
        buffer->Recon16(&c, 1);
        if (version > 1)
            buffer->Recon16(&d, 1);
        else
            d = -1;
        buffer->ReconString(name);
        ObjSelector *selector = folder->GetSelectorByGUID(guid);
        if (selector)
            collectResInfoForMultSel(selector, *this, 0);
        buffer->Recon32(&guid, 1);
    }
}

EArchiveFile *ESimsDataManager::GetArchiveFile()
{
    return 0;
}

EResource *ESimsDataManager::AllocateAndLoadResource(EFile *file, u32 id, u32 flags)
{
    switch (mLoading) {
    case kPreloading:
        preloadResources(*(EEvent *)id);
        mLoading = kIdle;
        break;
    case kWorking:
        if (!file->Tell()) {
            mSelector = (ObjSelector *)id;
            if (mSelector->mDataRequested == 1)
                preload(mSelector);
            mSelector = 0;
        } else if (id <= 1) {
            ESim *sim = (ESim *)file->Tell();
            sim->tProcessCommand(id);
            EMutexLock lock((EMutex *)this);
            sim->field_0x76c--;
        } else if (id == 2) {
            CasSimRenderer *renderer = (CasSimRenderer *)file->Tell();
            renderer->ProcessDataManagerCommand(id);
            EMutexLock lock((EMutex *)this);
            renderer->mQueuedCount--;
        }
        decWorkQueued();
        break;
    }
    return 0;
}

// `done` is signalled once mLoadTotal is known.
void ESimsDataManager::preloadResources(EEvent &done)
{
    ReconLoadObject(mSaveTypes, (iResFile *)Globs::pNghResFile, 0x6F626A74, 0, 0);
    mLoadTotal = mSaveTypes->size();
    ESemaphore *semaphore = (ESemaphore *)&done;
    if (semaphore->GetCount() < semaphore->GetMaxCount())
        semaphore->ESemaphore::Release();
    addRefList(*mSaveTypes, &mLoadCount);
}

void ESimsDataManager::undoPreload(ObjSelector *selector)
{
    if (selector->mDataLoaded) {
        ResIDs ids = ResIDs(eastl::allocator());
        collectResInfoForMultSel(selector, ids, 0);
        delRefList(ids);
        selector->mDataLoaded = 0;
    }
}

void ESimsDataManager::preload(ObjSelector *selector)
{
    if (selector->mDataLoaded != 1) {
        ResIDs ids = ResIDs(eastl::allocator());
        collectResInfoForMultSel(selector, ids, 0);
        addRefList(ids, 0);
        selector->mDataLoaded = 1;
    }
}

void ESimsDataManager::decWorkQueued()
{
    EMutexLock lock((EMutex *)this);
    if (--mWorkQueued == 0)
        mLoading = kIdle;
}

void ESimsDataManager::FlushCommands()
{
    _pResLoader->FlushCommandQueue();
}
