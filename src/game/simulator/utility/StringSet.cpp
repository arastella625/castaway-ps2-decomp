#include "game/simulator/utility/StringSet.h"

#include "game/simulator/core2/ResFileData.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/utility/StringBuffer.h"

// Wii: QuickStringSet, in the game's order.

void QuickStringSet::Copy(StringSet *other)
{
}

// NON_MATCHING: tools/asm_filter.py refuses it, so there is no count. Both sizes share one load,
// which the second test reaches by branching back; the filter takes that for a short loop whose
// branch GCC left in reorder mode (as in cXObject::Simulate). The game has the same branch, at
// 0x2637AC, with the implicit nop.
#ifdef NON_MATCHING
int QuickStringSet::Count(char language)
{
    if (mStrings)
        return mStrings->mStrings.size();
    if (mLocStrings)
        return mLocStrings->mStrings.size();
    return 0;
}
#endif

int QuickStringSet::size()
{
    return Count(0);
}

// 0 for an index off either end, or when only localised strings are loaded.
const char *QuickStringSet::GetString(int index, char language)
{
    if (mStrings) {
        if (index < 1 || index > mStrings->mStrings.size())
            return 0;
        return mStrings->mStrings[index - 1];
    }
    return 0;
}

ELocString QuickStringSet::GetLocString(int index)
{
    if (mLocStrings) {
        if (index < 1 || index > mLocStrings->mStrings.size())
            return mNoString;
        return mLocStrings->mStrings[index - 1];
    }
    return mNoString;
}

int QuickStringSet::GetNativeString(int index, char *language)
{
    return 0;
}

void QuickStringSet::SetString(int index, const u16 *text, char language)
{
}

void QuickStringSet::SetString(int index, const char *text, char language)
{
}

void QuickStringSet::InsertString(int index, const char *text, char language)
{
}

void QuickStringSet::RemoveString(int index, char language)
{
}

const char *QuickStringSet::GetDescription(int index, char language)
{
    return 0;
}

void QuickStringSet::SetDescription(int index, const char *text, char language)
{
}

void QuickStringSet::GetName(StringBuffer *name) const
{
    name->EraseInline();
}

void QuickStringSet::SetName(const StringBuffer *name)
{
}

void QuickStringSet::SetInfo(u32 resFile, s16 id, u32 type, bool a, char language)
{
    SetInfo(GetObjectFolder()->GetFileByID(resFile), id, type, a, language);
}

void QuickStringSet::SetLocInfo(u32 resFile, s16 id, u32 type, bool a, char language)
{
    SetLocInfo(GetObjectFolder()->GetFileByID(resFile), id, type, a, language);
}

int QuickStringSet::LoadRes(u32 resFile, s16 id)
{
    return LoadRes(GetObjectFolder()->GetFileByID(resFile), id);
}

int QuickStringSet::LoadLocRes(u32 resFile, s16 id)
{
    return LoadLocRes(GetObjectFolder()->GetFileByID(resFile), id);
}

int QuickStringSet::Save(u32 resFile, s16 id)
{
    return Save(GetObjectFolder()->GetFileByID(resFile), id);
}

// Points at the file's plain string set with this ID. The type and the last two are not used.
inline void QuickStringSet::SetInfoInline(iResFile *file, s16 id, u32 type, bool a, char language)
{
    mLocStrings = 0;
    mStrings = 0;
    if (file) {
        ResFileData *data = file->GetResFileData();
        if (data)
            mStrings = FindRes<const AStringSet>(data->mStringSets.begin(), data->mStringSets.end(), id);
    }
}

// The same for the localised strings, but without a file it leaves both pointers alone.
inline void QuickStringSet::SetLocInfoInline(iResFile *file, s16 id, u32 type, bool a, char language)
{
    if (file) {
        mLocStrings = 0;
        mStrings = 0;
        ResFileData *data = file->GetResFileData();
        if (data)
            mLocStrings = FindRes<const WStringSet>(data->mLocStringSets.begin(),
                                                    data->mLocStringSets.end(), id);
    }
}

void QuickStringSet::SetInfo(iResFile *file, s16 id, u32 type, bool a, char language)
{
    SetInfoInline(file, id, type, a, language);
}

void QuickStringSet::SetLocInfo(iResFile *file, s16 id, u32 type, bool a, char language)
{
    SetLocInfoInline(file, id, type, a, language);
}

// Wii: 'STR#', then 'CST' when LoadDef says it has no definition. Both searches are the same,
// since SetInfo ignores the type.
int QuickStringSet::LoadRes(iResFile *file, s16 id)
{
    SetInfoInline(file, id, 0x53545223, false, -1);
    int error = LoadDef(false, true);
    if (error) {
        SetInfoInline(file, id, 0x43535400, true, -1);
        error = LoadDef(false, true);
    }
    return error;
}

int QuickStringSet::LoadLocRes(iResFile *file, s16 id)
{
    SetLocInfoInline(file, id, 0x53545223, false, -1);
    return mLocStrings ? 0 : -1;
}

int QuickStringSet::Save(iResFile *file, s16 id)
{
    return 0;
}

int QuickStringSet::LoadDef(bool a, bool b)
{
    return 0;
}

int QuickStringSet::Save()
{
    return 0;
}

// The plain string set's ID, 0 without one.
s16 QuickStringSet::GetID()
{
    if (mStrings)
        return mStrings->mID;
    return 0;
}

ObjectDataID QuickStringSet::GetDataID() const
{
    return ObjectDataID(-1, 0);
}

// 1 when it worked, the other way round from LoadRes.
bool QuickStringSet::LoadFromDataID(const ObjectDataID &id)
{
    return LoadRes(id.GetNamespaceID(), (s16)id.GetResourceID()) == 0;
}

int QuickStringSet::LoadFromIndex(u32 index, int a)
{
    return 0;
}

int QuickStringSet::SaveDataByID(const ObjectDataID &id)
{
    return 0;
}

int QuickStringSet::GetResourceName(StringBuffer &name) const
{
    return 0;
}

int QuickStringSet::SetResourceName(const StringBuffer &name)
{
    return 0;
}

int QuickStringSet::GetDataSourceType() const
{
    return 1;
}

int QuickStringSet::LoadOnlyNameAndIDFromIndex(u32 index, int a)
{
    return 0;
}

int QuickStringSet::QueryInterface(u32 id, void **out)
{
    if (!out)
        return 0;
    switch (id) {
    case 1:
    case 0x6bc37bc5:
        AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

int QuickStringSet::AddRef()
{
    return ++mRefCount;
}

int QuickStringSet::Release()
{
    if (--mRefCount)
        return mRefCount;
    delete this;
    return 0;
}

StringSet *QuickStringSet::CreateInstance()
{
    return new QuickStringSet;
}

StringSet *StringSet::CreateInstance()
{
    return new QuickStringSet;
}

void StringSet::DestroyInstance(StringSet *strings)
{
    delete strings;
}

QuickStringSet::QuickStringSet()
{
    mRefCount = 0;
    mNoString.entry = (const ELocEntry *)&s_nullPointer;
    mLocStrings = 0;
    mStrings = 0;
}

QuickStringSet::~QuickStringSet()
{
}
