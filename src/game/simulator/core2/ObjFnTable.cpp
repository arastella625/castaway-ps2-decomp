#include "game/simulator/core2/ObjFnTable.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "common/StringFunctions.h"

// What an ObjFnData row holds past its ID, from GetTreeID and GetCheckTreeID: 35 tree IDs, one
// per entry point, then the 35 check trees.

int ObjFnTableQuickData::LoadFromIndex(u32 a, int b)
{
    return 0;
}

int ObjFnTableQuickData::LoadOnlyNameAndIDFromIndex(u32 a, int b)
{
    return 0;
}

ObjFnTable *ObjFnTableQuickData::CreateInstance()
{
    return new ObjFnTableQuickData;
}

ObjFnTableQuickData::ObjFnTableQuickData() : mID(0xffffffff, 0)
{
    mRefCount = 0;
    mData = 0;
    mBuilt = 0;
}

ObjFnTableQuickData::~ObjFnTableQuickData()
{
    delete mBuilt;
}

int ObjFnTableQuickData::GetDataSourceType() const
{
    return 1;
}

s16 ObjFnTableQuickData::GetTreeID(ObjEntryPoint entry) const
{
    s16 id = 0;
    if (entry >= 0 && entry < 35) {
        if (mData)
            id = mData->mTrees[entry];
        else if (mBuilt)
            id = mBuilt->mTrees[entry];
    }
    return id;
}

s16 ObjFnTableQuickData::GetCheckTreeID(ObjEntryPoint entry)
{
    s16 id = 0;
    if (entry >= 0 && entry < 35) {
        if (mData)
            id = mData->mCheckTrees[entry];
        else if (mBuilt)
            id = mBuilt->mCheckTrees[entry];
    }
    return id;
}

// Quick data is read-only.
void ObjFnTableQuickData::SetTreeID(ObjEntryPoint entry, s16 id)
{
}

void ObjFnTableQuickData::SetCheckTreeID(ObjEntryPoint entry, s16 id)
{
}

int ObjFnTableQuickData::Load(u32 file, s16 id)
{
    int result = Load(GetObjectFolder()->GetFileByID(file), id);
    if (result == 0) {
        mID.SetNamespaceID(file);
        mID.SetResourceID(id);
    }
    return result;
}

int ObjFnTableQuickData::Load(iResFile *file, s16 id)
{
    if (file) {
        ResFileData *data = file->GetResFileData();
        if (data) {
            mData = FindRes<const ObjFnData>(data->mObjFnTables.begin(), data->mObjFnTables.end(), id);
            if (mData)
                return 0;
        }
    }
    return -98;
}

// An object without a table of its own gets one whose only trees are the global init and main
// trees.
void ObjFnTableQuickData::BuildFromOldEntries(const ObjDefinition *definition)
{
    if (mBuilt == 0)
        mBuilt = new ObjFnData;
    memset(mBuilt, 0, sizeof(ObjFnData));
    mBuilt->mTrees[kObjEntryInit] = cXObject::GetGlobalInitTreeID();
    mBuilt->mTrees[kObjEntryMain] = cXObject::GetGlobalMainTreeID();
}

ObjectDataID ObjFnTableQuickData::GetDataID() const
{
    return mID;
}

int ObjFnTableQuickData::LoadFromDataID(const ObjectDataID &id)
{
    return Load(id.GetNamespaceID(), id.GetResourceID()) == 0;
}

int ObjFnTableQuickData::SaveDataByID(const ObjectDataID &id)
{
    return 0;
}

int ObjFnTableQuickData::GetResourceName(StringBuffer &name) const
{
    return 0;
}

int ObjFnTableQuickData::SetResourceName(const StringBuffer &name)
{
    return 0;
}

int ObjFnTableQuickData::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0x4be348e2:
        AddRef();
        *out = this;
        return 1;
    case 1:
        AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

int ObjFnTableQuickData::AddRef()
{
    return ++mRefCount;
}

int ObjFnTableQuickData::Release()
{
    if (--mRefCount != 0)
        return mRefCount;
    delete this;
    return 0;
}
