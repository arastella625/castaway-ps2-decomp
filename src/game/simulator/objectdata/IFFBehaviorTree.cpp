#include "game/simulator/objectdata/IFFBehaviorTree.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core2/HandleNode.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/XObjLang.h"

int IFFBehaviorTree::GetDataSourceType() const
{
    return 2;
}

int IFFBehaviorTree::AddRef()
{
    return ++field_0x60;
}

// Calls through the base, as the game makes them.
static inline ObjectDataBehaviorTree *AsTree(IFFBehaviorTree *tree)
{
    return (ObjectDataBehaviorTree *)tree;
}

// Wii: IConsoleUnknown::Release. At 0 the tree deletes itself through its virtual destructor.
int IFFBehaviorTree::Release()
{
    int count = field_0x60 - 1;
    field_0x60 = count;
    if (count != 0)
        return count;
    delete AsTree(this);
    return 0;
}

int IFFBehaviorTree::LoadOnlyNameAndIDFromIndex(u32 index, int a)
{
    return AsTree(this)->LoadFromIndex(index, a);
}
int IFFBehaviorTree::GetFromDataID(const ObjectDataID &id)
{
    return AsTree(this)->LoadFromDataID(id);
}

// The behaviour tree's interface ID, 0x2BEB2426, or 1; AddRef through the base's vtable.
int IFFBehaviorTree::QueryInterface(u32 id, void **out)
{
    if (out == 0)
        return 0;
    switch (id) {
    case 0x2beb2426:
        AsTree(this)->AddRef();
        *out = this;
        return 1;
    case 1:
        AsTree(this)->AddRef();
        *out = this;
        return 1;
    }
    return 0;
}

// Unloading inlined: the BHAV body is the tree's own array. The flag stays set, as on Wii.
IFFBehaviorTree::~IFFBehaviorTree()
{
    if (mLoaded) {
        delete[] mHeader;
        mHeader = 0;
    }
}

// Wii: the 'BHAV' resource with this ID from the namespace's file. The tree points into the
// handle's data (Wii locks the handle first and unlocks it after, PS2 does neither), takes the
// resource's name, and keeps the file's own ID for it.
int IFFBehaviorTree::LoadFromDataID(const ObjectDataID &id)
{
    mID = id;
    iResFile *file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    if (file == 0)
        return 0;
    Memory::HandleNode *node = file->GetByID(0x42484156, id.GetResourceID(), 0);
    if (node == 0)
        return 0;
    mHeader = (BehaviorHeader *)node->mData;
    mLoaded = 0;
    file->GetName(node, *(StringBuffer *)mResourceName);
    s16 resID = 0;
    file->GetID(node, &resID);
    SetResID(resID);
    return 1;
}

// Wii: the same by position among the file's 'BHAV' resources; the ID read back becomes mID.
int IFFBehaviorTree::LoadFromIndex(u32 namespaceID, int index)
{
    iResFile *file = GetObjectFolder()->GetFileByID(namespaceID);
    if (file == 0)
        return 0;
    Memory::HandleNode *node = file->GetByIndex(0x42484156, index, 0);
    if (node == 0)
        return 0;
    mHeader = (BehaviorHeader *)node->mData;
    mLoaded = 0;
    file->GetName(node, *(StringBuffer *)mResourceName);
    s16 resID = 0;
    file->GetID(node, &resID);
    SetResID(resID);
    mID.SetNamespaceID(namespaceID);
    mID.SetResourceID(resID);
    return 1;
}

// GetNumLocals and GetNumParams as SaveDataByID inlines them. The out-of-line bodies in
// Behavior.cpp have the Wii's returns; inlined, the game's blocks come out of this shape only:
// a result for the outer tests, returns inside the 0x8001 case, and `>= 5` tested first.
static inline u8 SavedNumLocals(const BehaviorHeader *h)
{
    u8 v;
    if (h->mSignature >= (s16)0x8002)
        v = h->mNumLocals;
    else if (h->mSignature == (s16)0x8001) {
        if (h->mNumLocals >= 5)
            return 4;
        return h->mNumLocals;
    } else
        v = 0;
    return v;
}

static inline u8 SavedNumParams(const BehaviorHeader *h)
{
    u8 v;
    if (h->mSignature >= (s16)0x8002)
        v = h->mNumParams;
    else if (h->mSignature != (s16)0x8001)
        v = 4;
    else {
        if (h->mNumParams >= 5)
            return 4;
        return h->mNumParams;
    }
    return v;
}

// Wii: the tree written back to the namespace's file as a 'BHAV' resource: a new handle with
// the header rebuilt field by field and the nodes copied after it, added under the tree's name,
// then written and the file updated.
int IFFBehaviorTree::SaveDataByID(const ObjectDataID &id)
{
    iResFile *file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    Memory::HandleNode *node = Memory::HAlloc((GetNumNodesInline() - 1) * 12 + 0x18);
    BehaviorHeader *out = (BehaviorHeader *)node->mData;
    out->mNumLocals = SavedNumLocals(mHeader);
    out->mNumNodes = GetNumNodesInline();
    out->mNumParams = SavedNumParams(mHeader);
    out->mSignature = GetStructVersion();
    // Written as a word, read back as a byte.
    *(u32 *)&out->field_0x8 = GetTreeVersionInline();
    out->mType = GetTypeInline();
    out->field_0x7 = 0;
    for (int i = 0; i < GetNumNodesInline(); i++)
        ((BehaviorNode *)((u8 *)out + 0xc))[i] = *GetNodeInline(i);
    file->Add(node, 0x42484156, id.GetResourceID(), *(StringBuffer *)mResourceName, true);
    if (file->GetError() == 0) {
        file->Write(node);
        file->GetError();
        file->Update();
    }
    return 1;
}
