#include "common/ReconBuffer.h"
#include "game/simulator/core/SimpleReconObject.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/HandleNode.h"
#include "game/simulator/core2/IFFSlotDescList.h"
#include "game/simulator/core2/ReconContainer.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/utility/StackString.h"

// The game inlines the destructor in the templates below.
inline ReconObject::~ReconObject() {}

// The game inlines it in SlotDescriptor's; the copy other code calls is in cXPerson.cpp.
inline RoutingSlot::RoutingSlot()
{
    mOffsetX = 0;
    mOffsetY = 0;
    mOffsetZ = 0;
    mFlags = 0;
    mMultiplier[0] = 0;
    mMultiplier[1] = 0;
    mMultiplier[2] = 0;
    mSnapTarget = -1;
    mMin = 16;
    mMax = 16;
    mOptimal = 16;
    mGradient = 0.1875f;
    mFacing = -2;
    mResolution = 16;
}

// The routing fields start as a new RoutingSlot's.
SlotDescriptor::SlotDescriptor()
{
    mType = -1;
    mOffset[0] = 0;
    mOffset[1] = 0;
    mOffset[2] = 0;
    RoutingSlot slot;
    mMultiplier[0] = slot.mMultiplier[0];
    mMultiplier[1] = slot.mMultiplier[1];
    mMultiplier[2] = slot.mMultiplier[2];
    mFlags = slot.mFlags;
    mSnapTarget = slot.mSnapTarget;
    mMin = slot.mMin;
    mMax = slot.mMax;
    mOptimal = slot.mOptimal;
    mGradient = slot.mGradient;
    mFacing = slot.mFacing;
    mResolution = slot.mResolution;
    field_0x10 = 0;
    field_0x14 = 0;
    mHeight = 0;
}

// Version 0 kept the height above the floor as a whole number, before 9 the facing was two flag
// bits, and before 10 the distances were in tiles, not sixteenths.
void SlotDescriptor::DoStream(ReconBuffer *buffer, int version)
{
    if (version <= 2) {
        buffer->ReconFloat(&mOffset[0], 1);
        buffer->ReconFloat(&mOffset[1], 1);
        if (version >= 1) {
            buffer->ReconFloat(&mOffset[2], 1);
        } else {
            s16 z = (s16)(int)mOffset[2];
            buffer->Recon16(&z, 1);
            mOffset[2] = z;
        }
        buffer->Recon16(&mType, 1);
        if (version >= 2) {
            s16 unused = 0;
            buffer->Recon16(&unused, 1);
        }
        if (buffer->IsReading()) {
            mMultiplier[0] = 0;
            mMultiplier[1] = 0;
            mMultiplier[2] = 0;
            mFlags = 0;
        }
    } else {
        buffer->Recon16(&mType, 1);
        buffer->ReconFloat(&mOffset[0], 1);
        buffer->ReconFloat(&mOffset[1], 1);
        buffer->ReconFloat(&mOffset[2], 1);
        buffer->Recon32(mMultiplier, 3);
        buffer->Recon32(&mFlags, 1);
        if (version >= 4)
            buffer->Recon32(&mSnapTarget, 1);
        if (version >= 5) {
            buffer->Recon32(&mMin, 1);
            buffer->Recon32(&mMax, 1);
            buffer->Recon32(&mOptimal, 1);
            buffer->Recon32(&field_0x10, 1);
            buffer->Recon32(&field_0x14, 1);
        }
        if (version >= 7)
            buffer->ReconFloat(&mGradient, 1);
    }
    if (version >= 8)
        buffer->Recon32(&mHeight, 1);
    if (version >= 9) {
        buffer->Recon32(&mFacing, 1);
    } else if (mFlags & 0x200) {
        mFlags &= ~0x200;
        mFacing = -3;
    } else if (mFlags & 0x400) {
        mFlags &= ~0x400;
        mFacing = -1;
    }
    if (version >= 10) {
        buffer->Recon32(&mResolution, 1);
    } else {
        mMax <<= 4;
        mMin <<= 4;
        mOptimal <<= 4;
        mGradient *= 0.0625f;
    }
}

typedef eastl::vector<SlotDescriptor, eastl::allocator> SlotDescriptors;

template <>
void DoContainerStream(SlotDescriptors &items, SlotDescriptor *, ReconBuffer *buffer, int version)
{
    StreamContainer(items, buffer, version);
}

// Wii: ReconStreamVector<T>, a vector as something that streams itself.
template <class T>
class ReconStreamVector {
public:
    typedef eastl::vector<T, eastl::allocator> Items;
    Items &mItems; // 0x00
    int mType;     // 0x04

    ReconStreamVector(Items &items, int type) : mItems(items), mType(type) {}
    void DoStream(ReconBuffer *buffer, int version)
    {
        DoContainerStream(mItems, mItems.begin(), buffer, version);
    }
};
typedef ReconStreamVector<SlotDescriptor> SlotStream;

template <>
void SimpleReconObject<SlotStream>::DoStream(ReconBuffer *buffer, int version)
{
    mObject->DoStream(buffer, version);
}
template <>
u32 SimpleReconObject<SlotStream>::GetType()
{
    return mType;
}
extern template class SimpleReconObject<SlotStream>;

// ReconBuilder::Compact's and Reconstitute's bodies (ReconBuilder.cpp), which the game has inlined
// in the two templates below.
static inline int CompactInline(ReconBuilder &builder, ReconObject *object, int version, iResFile *file,
                                s16 id)
{
    StackString<64> name;
    Memory::HandleNode *node = builder.Compact(object, version);
    if (!node)
        return -1;
    file->Add(node, object->GetType(), id, name, true);
    int error = file->GetError();
    if (error) {
        Memory::HFree(node);
        return error;
    }
    file->Write(node);
    error = file->GetError();
    if (error) {
        file->Remove(node);
        return error;
    }
    return 0;
}

static inline int ReconstituteInline(ReconBuilder &builder, ReconObject *object, iResFile *file, s16 id,
                                     int *version)
{
    Memory::HandleNode *node = file->GetByID(object->GetType(), id, ReconBuilder::Swizzle);
    if (node) {
        builder.Reconstitute(object, node, version);
        return 0;
    }
    return file->GetError();
}

// ReconLoadObject's body.
template <class T>
static inline int LoadInline(T *object, iResFile *file, int type, s16 id, int *version)
{
    SimpleReconObject<T> recon(object, type);
    ReconBuilder builder;
    return ReconstituteInline(builder, &recon, file, id, version);
}

template <>
int ReconSaveObject(SlotStream *object, iResFile *file, int type, int id, int version)
{
    SimpleReconObject<SlotStream> recon(object, type);
    ReconBuilder builder;
    return CompactInline(builder, &recon, version, file, id);
}

template <>
int ReconSaveVector(SlotDescriptors &v, iResFile *file, int type, s16 id, int version)
{
    SlotStream stream(v, type);
    return ReconSaveObject(&stream, file, type, id, version);
}

template <>
int ReconLoadVector(SlotDescriptors &v, iResFile *file, int type, s16 id, int *version)
{
    SlotStream stream(v, type);
    return LoadInline(&stream, file, type, id, version);
}
