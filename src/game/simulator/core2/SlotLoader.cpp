#include "game/simulator/core2/SlotLoader.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core/Behavior.h"
#include "common/EGlobal.h"
#include "game/simulator/core2/ObjectDataSlotDescList.h"

// 0x1E1C38
SlotLoader::SlotLoader(u32 namespaceID)
{
    mNamespaceID = namespaceID;
    field_0x4 = 0;
}

// 0x1E1C48. Empty, so the body is the compiler's: delete this when the in-charge flag's low
// bit is set.
SlotLoader::~SlotLoader()
{
}

inline ObjectSlot::ObjectSlot(const SlotDescriptor *descriptor)
{
    mXOffset = descriptor->mOffset[0];
    mYOffset = descriptor->mOffset[1];
    field_0x20 = descriptor->mOffset[2];
    mObjectID = 0;
    field_0x14 = descriptor->mFacing;
    field_0xc = descriptor->field_0x10;
    mFlags = descriptor->field_0x14;
    SetHeight(descriptor->mHeight);
}

inline RoutingSlot::RoutingSlot(const SlotDescriptor *descriptor)
{
    mOffsetX = descriptor->mOffset[0];
    mOffsetY = descriptor->mOffset[1];
    mOffsetZ = descriptor->mOffset[2];
    mFlags = descriptor->mFlags;
    mMultiplier[0] = descriptor->mMultiplier[0];
    mMultiplier[1] = descriptor->mMultiplier[1];
    mMultiplier[2] = descriptor->mMultiplier[2];
    mSnapTarget = descriptor->mSnapTarget;
    mMin = descriptor->mMin;
    mMax = descriptor->mMax;
    mOptimal = descriptor->mOptimal;
    mGradient = descriptor->mGradient;
    mFacing = descriptor->mFacing;
    mResolution = descriptor->mResolution;
}

inline SpriteSlot::SpriteSlot(const SlotDescriptor *descriptor, cXObject *object)
{
    mOffsetX = descriptor->mOffset[0];
    mOffsetY = descriptor->mOffset[1];
    mAltOffset = descriptor->mOffset[2];
    mObject = object;
    Globs::pEORGlobals->AllocSpriteRenderer(object);
    mSpriteID = 0;
    field_0x1c = 0;
    field_0x20 = 400;
    field_0x24 = 0;
    field_0x28 = 0;
    field_0x30 = 0;
    mTicksLeft = 0;
    mPriority = 0;
    mShowOverInactivePeople = 0;
    mBalloonSprite = -1;
    mOverlaySprite = -1;
    field_0x4c = descriptor->mOffset[2];
    Reset();
}

// 0x1C1148. Wii: Load.
int SlotLoader::Load(s16 id, eastl::vector<ObjectSlot, eastl::allocator> *objectSlots,
                     eastl::vector<RoutingSlot, eastl::allocator> *routingSlots,
                     eastl::vector<SpriteSlot, eastl::allocator> *spriteSlots, cXObject *object)
{
    ConsoleAutoRefCount<ObjectDataSlotDescList> list;
    if (!GetSmartDataFactory()->GetDataByResFile(0x2c030753, mNamespaceID, list.AsPPTypeParam()))
        return 0;
    if (!list->LoadFromDataID(ObjectDataID(mNamespaceID, (u16)id)))
        return 0;
    if (field_0x4 == 0)
        field_0x4 = list->GetStringSetID();
    for (int i = 0; i < list->GetNumSlots(); i++) {
        SlotDescriptor *descriptor = list->GetSlot(i);
        if (descriptor->mType == 0) {
            if (objectSlots != 0) {
                ObjectSlot slot(descriptor);
                objectSlots->push_back(slot);
            }
        } else if (descriptor->mType == 1) {
            if (spriteSlots != 0 && object != 0) {
                SpriteSlot slot(descriptor, object);
                spriteSlots->push_back(slot);
            }
        } else if (descriptor->mType == 3) {
            if (routingSlots != 0) {
                RoutingSlot slot(descriptor);
                routingSlots->push_back(slot);
            }
        }
    }
    return 1;
}

// The inverse of the constructor above: type 0, then the fields back where it read them.
void ObjectSlot::WriteSlot(SlotDescriptor *descriptor) const
{
    descriptor->mType = 0;
    descriptor->field_0x10 = field_0xc;
    descriptor->field_0x14 = mFlags;
    descriptor->mHeight = mHeight;
    descriptor->mFacing = field_0x14;
    descriptor->mOffset[0] = mXOffset;
    descriptor->mOffset[1] = mYOffset;
    descriptor->mOffset[2] = field_0x20;
}

// Type 1. The third offset is written twice, first from 0x4c and then from the alt offset,
// which is the value that stays.
void SpriteSlot::WriteSlot(SlotDescriptor *descriptor) const
{
    descriptor->mOffset[2] = field_0x4c;
    descriptor->mType = 1;
    descriptor->mOffset[0] = mOffsetX;
    descriptor->mOffset[1] = mOffsetY;
    descriptor->mOffset[2] = mAltOffset;
}
