#include "game/simulator/core/ObjSelector.h"

#include "game/simulator/core2/ObjFnTable.h"
#include "game/simulator/objectdata/XObjLang.h"

ObjSelector::ObjSelector()
    : mNamespaceID(0xffffffff), mSemiNamespaceID(0xffffffff), mBehavior(0), field_0x10(0),
      mTreeTab(0), mFolder(0), mResFileData(0), mMasterSelector(0), mFnTable(0), mInstanceCount(0),
      field_0x9c(0), field_0xa0(-1), mInitTreeVersion(-1), mMainTreeVersion(-1), mFlags(0),
      mCachedCatalogResource(0), mUserName(0), mUserLastName(0), mSimDescription(0), mServiceNPC(0),
      mThumbnail(0), mSimulatorPerson(0), mDataRequested(0), mDataLoaded(0), mNext(0)
{
    SetDefID(-1);
    field_0x0 = 0;
    for (int i = 0; i < 8; i++) {
        mAnimTables[i] = 0;
        field_0x60[i] = 0;
    }
}

ObjSelector::~ObjSelector()
{
    mFnTable = 0;
}

static inline const ObjDefinition *GetDef(const ObjSelector *selector)
{
    const ObjectDataObjDefinition &definition = selector->mObjDefinition;
    return definition.mDefinition;
}

// Wii's name. Whether the type's data is there; for the whole of a multi-tile object, whether each
// part's is.
bool ObjSelector::IsPreloaded() const
{
    bool ready = false;
    if (mDataLoaded == 1 || GetDef(this)->field_0xc0 == 0)
        ready = true;
    if (GetDef(this)->field_0xc0 == 0) {
        ObjectFolder *folder = GetObjectFolder();
        int master = GetDef(this)->mMasterID;
        for (ObjSelector *part = folder->GetNextSelector(0); part && ready; part = folder->GetNextSelector(part)) {
            if (part->mObjDefinition.mDefinition->mMasterID == master
                && part->mObjDefinition.mDefinition->field_0xc0 != 0 && part->TestFromSameFile(this)
                && part->mDataLoaded != 1)
                ready = false;
        }
    }
    return ready;
}
