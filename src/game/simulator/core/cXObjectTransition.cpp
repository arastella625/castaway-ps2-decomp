#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/GameData.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/cXObject.h"

// Sends the family to another lot. Only the Sims whose IDs are in this object's temps go: they
// remember the lot they come from (person data 0x2B), and everyone else gets 0 there.
void cXObject::TransitionToLot(s16 lot, s16 type, s16 transition)
{
    if (type != 5)
        return;
    Neighborhood *neighborhood = GetNeighborhood();
    for (s16 id = neighborhood->GetNextNeighborIDInline(0); id; id = neighborhood->GetNextNeighborIDInline(id))
        neighborhood->FindNeighborByIDInline(id)->mPersonData[0x2b] = 0;
    s16 *temps = mTemps;
    for (int i = 0; i < 6; i++) {
        if (temps && temps[i] > 0) {
            Neighbor *neighbor = neighborhood->FindNeighborByIDInline(temps[i]);
            if (neighbor) {
                s16 from = _globals.mHouse->mLot;
                neighbor->mPersonData[0x2b] = from;
            }
        }
    }
    Globs::pEORGlobals->field_0x48c = 1;
    Globs::pEORGlobals->mTransitionLot = lot;
    Globs::pEORGlobals->field_0x47c = 1;
    Globs::pEORGlobals->mTransitionID = transition;
    Family *family = GetNeighborhood()->GetFamilyInline(_gd.GetSelectedFamily());
    if (family)
        family->SetHouseNumber(Globs::pEORGlobals->mTransitionLot);
}

#ifdef NON_MATCHING
// Not matched: 1 of 245 words is missing. The game loads the sync operand into v0 and copies it
// to a1 for GetShortComboValueOutOfLine; ours loads it into a1. Tried: the operand as u8, s8, s16,
// u16, int and u32 on either side of SetSyncObject, read before and inside the if, through a getter,
// a local and a second inline (s8 to u8 leaves an andi).
#include "game/ISimsObjectModel.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/TreeSim.h"

#undef OBJECT_ERROR_CHECK
#define OBJECT_ERROR_CHECK(condition, code) TREE_CHECK(this, condition, code, return -1)

// Wii's names, all but the fields'.
class AnimateObjectParam {
public:
    u8 mFlags;      // 0x00
    u8 mTagTarget;  // 0x01
    u16 mOwner;     // 0x02
    u16 mData;      // 0x04
    u8 mSyncObject; // 0x06
    u8 pad_0x7;

    bool GetUseStackObject() const { return mFlags & 1; }
    bool GetIgnoreAnimTags() const { return (mFlags >> 1) & 1; }
    bool GetPreloadOnly() const { return (mFlags >> 2) & 1; }
    bool GetSyncObjectLocUsed() const { return (mFlags >> 3) & 1; }
    bool GetObjAnimTableUsed() const { return (mFlags >> 4) & 1; }
    bool GetRunImmediate() const { return (mFlags >> 5) & 1; }
    u16 GetAnimationIndex() const { return mData; }
};

// Wii: ObjAnimFlags, the bits of variable 0x38, and the functions on them.
static inline void SetObjAnimFlag(cXObject *object, int flag, bool on)
{
    s16 flags = object->GetData(0x38);
    if (on)
        flags |= flag;
    else
        flags &= ~flag;
    object->SetData(0x38, flags);
}
static inline bool GetObjAnimFlag(cXObject *object, int flag)
{
    return (object->GetDataOutOfLine(0x38) & flag) != 0;
}

// Wii: cXObject::SetSyncObject. The operand is read by the object whose tree this is.
static inline void SetSyncObject(cXObject *object, u8 combo, cXObject *reader)
{
    s16 scope;
    s16 data;
    s16 id = 0;
    object->GetShortComboValueOutOfLine(combo, &scope, &data);
    reader->InterpValue(scope, data, 0, 0, &id, 0);
    cXObject *other = GetObjectModule()->GetObjectFromID(id);
    if (!other || other == object) {
        object->mSyncObject = 0;
        object->mSyncTime = 0.0f;
        object->mWaitingForSync = 0;
    } else if (object->mSyncObject != other) {
        object->mSyncObject = other;
        object->mWaitingForSync = 1;
        object->mSyncTime = 0.0f;
    }
}

// Primitive: plays an animation of this object's model or the stack object's.
long cXObject::TryAnimateObject(StackElem *elem, XPrimParam *operand)
{
    AnimateObjectParam param = *(AnimateObjectParam *)operand;
    cXObject *object;
    if (param.GetUseStackObject()) {
        object = GetObjectFromID(elem->mStackObject);
        OBJECT_ERROR_CHECK(object, 0x15);
    } else {
        object = this;
    }
    ISimsObjectModel *model = (ISimsObjectModel *)object->GetISimInstance()->DynamicCast(&ISimsObjectModel::m_typeInfo);
    OBJECT_ERROR_CHECK(model, 0x15);
    s16 animation;
    if (param.GetObjAnimTableUsed()) {
        animation = object->GetData(0);
        u16 index = param.GetAnimationIndex();
        if (!index) {
            index = GetTemp(0);
            if (!model->GetAnimRefByIndex(index, false)) {
                SetError(0x42);
                Error(0x42);
                return -1;
            }
        }
        object->SetData(0x23, index);
    } else {
        if (InterpValue(param.mOwner, param.mData, 0, 0, &animation, 0) == -1)
            return -1;
        object->SetData(0x23, 0);
    }
    SetObjAnimFlag(object, 2, param.GetRunImmediate());
    SetObjAnimFlag(object, 1, param.GetObjAnimTableUsed());
    if (!param.GetRunImmediate() && !GetObjAnimFlag(object, 8)) {
        SetObjAnimFlag(object, 4, true);
        SetObjAnimFlag(object, 8, true);
    }
    if (param.GetPreloadOnly()) {
        if (param.GetSyncObjectLocUsed()) {
            if (object)
                SetSyncObject(object, param.mSyncObject, this);
        } else {
            ClearSyncObject();
        }
        return model->PreloadAnimation(animation);
    }
    s16 *tag = elem->GetLocals() + param.mTagTarget;
    if (!param.GetIgnoreAnimTags())
        return model->TryAnimateObject(animation, tag);
    return model->TryAnimateObject(animation, 0);
}
#endif
