#include "game/simulator/core/FloatConstants.h"

#include "common/StringFunctions.h"
#include "game/simulator/core2/ResFileData.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/XObjLang.h"

// 0x249AD0. Wii: LoadFromIndex.
int FloatConstantsQuickData::LoadFromIndex(u32 index, int a)
{
    return 0;
}

// 0x249AD8. Wii: GetResourceName.
int FloatConstantsQuickData::GetResourceName(StringBuffer &name) const
{
    return 0;
}

// 0x249AE0. Wii: SetResourceName.
int FloatConstantsQuickData::SetResourceName(const StringBuffer &name)
{
    return 0;
}

// 0x249AE8. Wii: LoadOnlyNameAndIDFromIndex.
int FloatConstantsQuickData::LoadOnlyNameAndIDFromIndex(u32 index, int a)
{
    return 0;
}

// 0x249AF0. Wii: CreateInstance.
FloatConstants *FloatConstantsQuickData::CreateInstance()
{
    return new FloatConstantsQuickData;
}

// 0x249B18. Wii: FloatConstants::CreateInstance, the same.
FloatConstants *FloatConstants::CreateInstance()
{
    return new FloatConstantsQuickData;
}

// 0x249B50. Wii: the constructor.
FloatConstantsQuickData::FloatConstantsQuickData() : mDataID(-1, 0), mData(0), mRefCount(0)
{
}

// 0x249BA0. Wii: the destructor.
FloatConstantsQuickData::~FloatConstantsQuickData()
{
    mData = 0;
}

// 0x249BD8. Wii: Get. The number of a name, or `missing`. Looks at every name in turn, though
// Has searches the sorted table.
f32 FloatConstantsQuickData::Get(const char *name, f32 missing, bool a)
{
    if (mData) {
        for (const FloatConstantItem *i = mData->mItems.begin(); i != mData->mItems.end(); ++i) {
            if (strcmp(i->mName, name) == 0)
                return i->mValue;
        }
    }
    return missing;
}

// 0x249C70. Wii: Has.
bool FloatConstantsQuickData::Has(const char *name)
{
    return mData && findItem(mData->mItems.begin(), mData->mItems.end(), name);
}

// 0x249CB8. Wii: Load. 0 when it worked.
int FloatConstantsQuickData::Load(u32 resFile, s16 id)
{
    int error = Load(GetObjectFolder()->GetFileByID(resFile), id);
    if (error == 0) {
        mDataID.SetNamespaceID(resFile);
        mDataID.SetResourceID(id);
    }
    return error;
}

// 0x249D48. Wii: Load(iResFile *, s). -0x62 when the file has no quick data; a missing table is
// no error and leaves the object empty.
int FloatConstantsQuickData::Load(iResFile *file, s16 id)
{
    if (file) {
        ResFileData *data = file->GetResFileData();
        if (data) {
            mData = FindRes<const FloatConstantsData>(data->mFloatConstants.begin(),
                                                      data->mFloatConstants.end(), id);
            return 0;
        }
    }
    return -0x62;
}

#ifdef NON_MATCHING
// Not matched: 40 of 44 words line up. The game copies strcmp's result to $v1 before testing it.
// Tried: nested ifs, a result variable, else chains, the order test reversed and ?:.
// 0x249DB8. Wii: findItem, a binary search that calls itself on the Wii; a loop here.
const FloatConstantItem *FloatConstantsQuickData::findItem(const FloatConstantItem *begin,
                                                           const FloatConstantItem *end,
                                                           const char *name)
{
    int count = end - begin;
    if (count <= 0)
        return 0;
    if (count == 1) {
        if (strcmp(begin->mName, name) == 0)
            return begin;
        return 0;
    }
    const FloatConstantItem *middle = begin + count / 2;
    int order = strcmp(name, middle->mName);
    if (order == 0)
        return middle;
    if (order > 0)
        return findItem(middle + 1, end, name);
    return findItem(begin, middle, name);
}
#endif

// 0x249E68. Wii: GetDataID.
ObjectDataID FloatConstantsQuickData::GetDataID() const
{
    return mDataID;
}

// 0x249E98. Wii: LoadFromDataID. 1 when it worked, the other way round from Load.
int FloatConstantsQuickData::LoadFromDataID(const ObjectDataID &id)
{
    return Load(id.GetNamespaceID(), (s16)id.GetResourceID()) == 0;
}

// 0x249ED0. Wii: SaveDataByID.
int FloatConstantsQuickData::SaveDataByID(const ObjectDataID &id)
{
    return 0;
}

// 0x249ED8. Wii: QueryInterface.
int FloatConstantsQuickData::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0x2bec8a06:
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

// 0x249F48. Wii: GetDataSourceType.
int FloatConstantsQuickData::GetDataSourceType() const
{
    return 1;
}

// 0x249F50. Wii: AddRef.
int FloatConstantsQuickData::AddRef()
{
    return ++mRefCount;
}

// 0x249F60. Wii: Release.
int FloatConstantsQuickData::Release()
{
    if (--mRefCount != 0)
        return mRefCount;
    delete this;
    return 0;
}
