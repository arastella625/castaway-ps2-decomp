#include "game/ISimsObjectModel.h"
#include "engine/resource/ERModel.h"
#include "game/EHouse.h"
#include "game/EIWallPart.h"
#include "game/simulator/core/cXObject.h"

// The room on the far side of a door or window's wall, or -1 for an object that isn't one.
s16 ISimsObjectModel::GetAdjacentRoom(bool refresh)
{
    if (refresh)
        mWall = 0;
    if (mObject->IsPortal()) {
        if (!mWall)
            SetWallForPortal();
        if (mWall)
            return mWall->GetAdjacentRoom();
    }
    return -1;
}

void ISimsObjectModel::UpdateAnimController()
{
    mAnimController.Update(0, 0, EVec3(1.0f));
}

void ISimsObjectModel::SafeDelete()
{
    delete this;
}

const ETypeInfo *ISimsObjectModel::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ISimsObjectModel::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ISimsObjectModel::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ISimsObjectModel::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

ISimInstance *ISimsObjectModel::GetShadow()
{
    return mShadow;
}

void ISimsObjectModel::InsertSubModelsInHouse(ERLevel *level)
{
    for (NLIteratorPtrType *it = mSubModels.Head(); it; it = it->mNext)
        level->InsertInstance((ISimInstance *)it->mValue, 0);
}

void ISimsObjectModel::PropigateFlagsToSubModels()
{
    for (NLIteratorPtrType *it = mSubModels.Head(); it; it = it->mNext)
        ((ISimInstance *)it->mValue)->BaseSimInstance()->SetFlags(mFlags);
}

void ISimsObjectModel::RemoveSubModelsFromHouse(ERLevel *level)
{
    for (NLIteratorPtrType *it = mSubModels.Head(); it; it = it->mNext) {
        ISimInstance *model = (ISimInstance *)it->mValue;
        level->RemoveInstance(model);
        if (model->GetShadow())
            level->RemoveInstance(model->GetShadow());
        if (model->mLights[0])
            level->RemoveLight(model->mLights[0]);
        if (model->mLights[1])
            level->RemoveLight(model->mLights[1]);
    }
}

// The model is its own shadow, when the model file says it casts one.
void ISimsObjectModel::CreateShadow()
{
    mShadow = 0;
    if (mModel && mModel->mMdf.field_0x30) {
        mShadow = this;
        mInstanceFlags |= 0x20000;
        EIStaticModel::mAnimController = &mAnimController;
    }
}

void ISimsObjectModel::SetOutOfWorld()
{
}

void ISimsObjectModel::StartBurp()
{
}

// Word 0x4E of the definition: 0 for an object that isn't a tree, else the tree's type plus 1.
int ISimsObjectModel::GetTreeType()
{
    if (mObject && mObject->GetDef()[0x4e])
        return mObject->GetDef()[0x4e] - 1;
    return 4;
}

bool ISimsObjectModel::IsMultiTilePart()
{
    return (*(u8 **)&mObject->GetDef()[0x60])[9] != 0;
}
