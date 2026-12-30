#include "game/simulator/core/OwnableItem.h"

#include "common/ReconBuffer.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core2/RelMatrix.h"

typedef eastl::vector<OwnableItem::OwnerInfo, eastl::allocator> OwnerList;

// The game calls this instance's empty() rather than inlining it.
template <> bool OwnerList::empty() const; // 0x258168

// Wii calls ObjectItem's constructor here; PS2 has it inline.
inline ObjectItem::ObjectItem(cXObject *object)
    : field_0x8(*(u32 *)&object->mDef[0xe]), field_0xc(-1), field_0xe(object->GetData(0x29)),
      field_0x10(object->GetData(0xf)), field_0x12(object->GetData(0x27)),
      mAttributes(eastl::allocator())
{
}

OwnableItem::OwnableItem(cXObject *object) : ObjectItem(object), mOwners(eastl::allocator())
{
    SetupOwnershipInfo(object);
}

OwnableItem::OwnableItem(u32 guid) : ObjectItem(guid), mOwners(eastl::allocator())
{
}

// Sorted by points, the highest first.
void OwnableItem::AddOwner(OwnerInfo &info)
{
    for (OwnerInfo *i = mOwners.begin(); i != mOwners.end(); i++) {
        if (i->mPoints < info.mPoints) {
            mOwners.insert(i, info);
            return;
        }
    }
    mOwners.push_back(info);
}

// The Sim with the most points, or 0.
s16 OwnableItem::GetOwnerID() const
{
    if (mOwners.empty())
        return 0;
    return mOwners[0].mOwner;
}

int OwnableItem::GetOwnershipPoints(s16 a) const
{
    for (const OwnerInfo *i = mOwners.begin(); i != mOwners.end(); i++) {
        if (i->mOwner == a)
            return i->mPoints;
    }
    return 0;
}

s8 OwnableItem::GetCategory() const
{
    return 1;
}

// Fills the owners from the object's relationships: every Sim with ownership points above 0.
void OwnableItem::SetupOwnershipInfo(cXObject *object)
{
    mOwners.clear();
    RelMatrix *relations = object->mRelMatrix;
    for (int i = 0; i < relations->CountKeys(); i++) {
        OwnerInfo info;
        info.mOwner = relations->GetNthKey(i);
        info.mPoints = relations->GetValue(info.mOwner, 0);
        if (info.mPoints > 0)
            AddOwner(info);
    }
}

// ObjectItem's MakeObject, then LoadItemInfo once more (ObjectItem's already ran it once).
cXObject *OwnableItem::MakeObject(Family *family, s16 a)
{
    cXObject *object = MakeObjectInline(family, a);
    LoadItemInfo(object, family, a);
    return object;
}

// ObjectItem's LoadItemInfo, then the owners go back into the object's relationships.
void OwnableItem::LoadItemInfo(cXObject *object, Family *family, s16 a)
{
    LoadItemInfoInline(object, family, a);
    RelMatrix *relations = object->mRelMatrix;
    for (OwnerInfo *i = mOwners.begin(); i != mOwners.end(); ++i)
        relations->SetValue(i->mOwner, 0, i->mPoints);
}

// ObjectItem's fields, then the owners.
void OwnableItem::DoStream(ReconBuffer *buffer, int version)
{
    ObjectItem::DoStream(buffer, version);
    s16 count = mOwners.size();
    buffer->Recon16(&count, 1);
    for (int i = 0; i < count; i++) {
        if (buffer->IsReading()) {
            OwnerInfo info;
            buffer->Recon16(&info.mOwner, 1);
            buffer->Recon16(&info.mPoints, 1);
            mOwners.push_back(info);
        } else {
            OwnerInfo info = mOwners[i];
            buffer->Recon16(&info.mOwner, 1);
            buffer->Recon16(&info.mPoints, 1);
        }
    }
}

OwnableItem::~OwnableItem()
{
}
