// cXObject's constructor and destructor.
#include "game/simulator/core/cXObject.h"

#include "common/EGlobal.h"
#include "game/ISimInstance.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/PassiveInfluenceSystem.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core2/RelMatrix.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/utility/StringSet.h"

cXObject::cXObject(ObjSelector *selector, ObjectModule *module)
    : mObjectSlots(eastl::allocator()), mRoutingSlots(eastl::allocator()),
      mSpriteSlots(eastl::allocator())
{
    mObject = this;
    field_0x120 = 0;
    mSelector = selector;
    mModule = module;
    GetObjectFolder()->CreatingInstance(mSelector);
    mRelMatrix = RelMatrix::CreateInstance();
    mMiscFlags = 0;
    mID = 0;
    mDef = mSelector->GetDefinition();
    mTileX = 0;
    mTileY = 0;
    field_0xcc = 0.0f;
    mLevel = 0;
    mRect.SetWhole(0, 0, 0, 0);
    mNext = 0;
    SetMiscFlag(0x200, true);

    mNumAttrs = mDef[0x3a];
    if (mNumAttrs == 0)
        mNumAttrs = 8;
    mAttrs = new s16[mNumAttrs];
    mNumSemiAttrs = 0;
    mSemiAttrs = 0;
    mStaticAttrs = 0;
    mNumStaticAttrs = mDef[0x3b];
    if (mNumStaticAttrs > 0)
        mStaticAttrs = new s16[mNumStaticAttrs];
    mCachedCatalogResource = 0;

    // The semi-global attributes are as many as the strings of set 0x100 in that namespace.
    u32 semi = mSelector->GetSemiNamespaceID();
    if (semi != 0xffffffff) {
        ConsoleAutoRefCount<StringSet> names(
            GetObjectFolder()->GetNamespaceSelector(semi)->GetStringSet(0x100));
        if (names.mObject)
            names.mObject->AddRef();
        if (names && names->size() > 0) {
            mNumSemiAttrs = names->size();
            mSemiAttrs = new s16[mNumSemiAttrs];
        }
    }

    int i;
    for (i = 0; i < mNumAttrs; i++)
        mAttrs[i] = 0;
    for (i = 0; i < mNumSemiAttrs; i++)
        mSemiAttrs[i] = 0;
    for (i = 0; i < mNumStaticAttrs; i++)
        mStaticAttrs[i] = 0;
    for (i = 0; i < 8; i++)
        mTemps[i] = 0;
    mIndexedData = 0;
    mNumIndexedData = 0;
    mSyncObject = 0;
    mSyncTime = 0.0f;
    mWaitingForSync = 0;
    mSyncStartFrame = _framecount;
}

cXObject::~cXObject()
{
    GetObjectModule()->ClearAwarenessOfObject(this);
    if (mISimInstance)
        Globs::pEORGlobals->DestroyInstance(&mISimInstance);
    mISimInstance = 0;
    mESimPerson = 0;
    Globs::pEORGlobals->FreeSpriteRenderer(this);
    GetObjectFolder()->DeletingInstance(mSelector);
    delete[] mAttrs;
    delete[] mSemiAttrs;
    delete[] mStaticAttrs;
    delete[] mIndexedData;
    if (GetSoundPlayer())
        GetSoundPlayer()->QuietBySourceID(mID);
    RelMatrix::DestroyInstance(mRelMatrix);
    GetSimulator()->GetPassiveInfluenceSystem()->RemoveObjectFromMap(this);
}
