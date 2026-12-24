#include "game/simulator/objectdata/ObjectDataObjDefinition.h"
#include "game/simulator/utility/StackString.h"
#include "game/simulator/core2/HandleNode.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/core2/ResFileData.h"
#include "game/simulator/objectdata/XObjLang.h"

ObjectDataObjDefinition::ObjectDataObjDefinition()
{
    mRefCount = 0;
    mResID = 0;
    mOwnsDefinition = 0;
    field_0x1b = 0;
    mDefinition = 0;
    mName = "";
}

ObjectDataObjDefinition::~ObjectDataObjDefinition()
{
    Reset();
}

void ObjectDataObjDefinition::Detach()
{
    mOwnsDefinition = 0;
}

void ObjectDataObjDefinition::Reset()
{
    if (mOwnsDefinition) {
        delete mDefinition;
        mDefinition = 0;
        mOwnsDefinition = 0;
    }
}

ObjectDataObjDefinition &ObjectDataObjDefinition::operator=(const ObjDefinition &definition)
{
    ResetInline();
    mDefinition = (ObjDefinition *)&definition;
    StackString<64> name("??????????????????");
    SetResourceName(&name);
    SetResID(definition.mResourceID);
    return *this;
}

void ObjectDataObjDefinition::SetOwnDefinition(ObjDefinition *definition)
{
    ResetInline();
    mDefinition = definition;
    mOwnsDefinition = definition != 0;
    StackString<64> name("????");
    SetResourceName(&name);
    SetResID(definition->mResourceID);
}

void ObjectDataObjDefinition::SetResourceName(StringBuffer *name)
{
    mName = name->c_str();
}

void ObjectDataObjDefinition::SetResID(s16 id)
{
    mResID = id;
}

// Wii: FindResIndirect<const ObjDefinition *>, a binary search of the definition pointers by
// the ID each points at. The same shape as EGlobal.cpp's FindRes; the recursion is a loop.
template <>
const ObjDefinition *const *FindResIndirect(const ObjDefinition *const *begin,
                                            const ObjDefinition *const *end, int id)
{
    // One variable holds the count and then the difference, as the game's v1 does.
    int count = end - begin;
    if (count <= 0)
        return 0;
    if (count == 1) {
        if ((*begin)->mResourceID == id)
            return begin;
        return 0;
    }
    const ObjDefinition *const *middle = begin + count / 2;
    count = id - (*middle)->mResourceID;
    if (count == 0)
        return middle;
    if (count > 0)
        return FindResIndirect(middle + 1, end, id);
    return FindResIndirect(begin, middle, id);
}

// operator=, as LoadFromQDataByID inlines it: written in place, the string's buffer address
// comes out as `ori`, the game's out-of-line copy's shape, where the inlined one has `addiu`.
static inline void AssignDefinition(ObjectDataObjDefinition *data, const ObjDefinition &definition)
{
    data->ResetInline();
    data->mDefinition = (ObjDefinition *)&definition;
    StackString<64> name("??????????????????");
    data->SetResourceName(&name);
    data->SetResID(definition.mResourceID);
}

int ObjectDataObjDefinition::LoadFromQDataByID(u32 namespaceID, s16 id)
{
    ResetInline();
    ResFileData *data = GetObjectFolder()->GetFileByID(namespaceID)->GetResFileData();
    const ObjDefinition *const *entry = FindResIndirect<const ObjDefinition *>(
        (const ObjDefinition *const *)data->mObjDefinitions.begin(),
        (const ObjDefinition *const *)data->mObjDefinitions.end(), id);
    AssignDefinition(this, **entry);
    return 1;
}

int ObjectDataObjDefinition::GetResourceName(StringBuffer *name) const
{
    if (mName.mpEnd == mName.mpBegin)
        return 0;
    name->copy(mName.mpBegin);
    return 1;
}

u32 ObjectDataObjDefinition::GetResourceType() const
{
    return 0x4F424A44;
}

int ObjectDataObjDefinition::LoadFromDBByID(u32 namespaceID, s16 id)
{
    return 0;
}

int ObjectDataObjDefinition::SaveToDB(u32 namespaceID, s16 id, StringBuffer &name)
{
    return 0;
}

int ObjectDataObjDefinition::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    if (id == 1 || id == 0x4BFB20D4) {
        AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

int ObjectDataObjDefinition::AddRef()
{
    return ++mRefCount;
}

int ObjectDataObjDefinition::Release()
{
    if (--mRefCount != 0)
        return mRefCount;
    delete this;
    return 0;
}

int ObjectDataObjDefinition::LoadFromIFFByID(u32 namespaceID, s16 id)
{
    ResetInline();
    iResFile *file = GetObjectFolder()->GetFileByID(namespaceID);
    Memory::HandleNode *node = file->GetByID(0x4F424A44, id, 0);
    if (node == 0)
        return 0;
    AssignDefinition(this, *(const ObjDefinition *)node->mData);
    StackString<64> name;
    file->GetName(node, name);
    mName = name.c_str();
    s16 resID = 0;
    file->GetID(node, &resID);
    SetResID(resID);
    return 1;
}

int ObjectDataObjDefinition::SaveToIFFFile(u32 namespaceID, s16 id, StringBuffer &name)
{
    iResFile *file = GetObjectFolder()->GetFileByID(namespaceID);
    Memory::HandleNode *node = Memory::HAlloc(sizeof(ObjDefinition));
    *(ObjDefinition *)node->mData = *mDefinition;
    file->Add(node, 0x4F424A44, id, name, true);
    if (file->GetError() == 0) {
        file->Write(node);
        file->GetError();
        file->Update();
    }
    return 1;
}
