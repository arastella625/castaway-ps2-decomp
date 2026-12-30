#include "common/EGlobal.h"
#include "common/eastl.h"
#include "engine/resource/ERModel.h"
#include "game/animation/WindTree.h"
#include "game/level/EMidLotInstance.h"
#include "game/level/ERLevel.h"
#include "game/level/MidLotInstanceFactory.h"
#include "game/simulator/core/Neighborhood.h"

static inline eastl::vector<MidLotObject, eastl::allocator> &Objects(ERLevel *level)
{
    return *(eastl::vector<MidLotObject, eastl::allocator> *)level->mMidLotObjects;
}

// An instance for each object the level's file places away from the lot. The model says the type,
// with the animation where two types share a model.
void ERLevel::CreateMidLotObjects()
{
    for (int i = 0; i < mNumMidLotInstances; i++) {
        int type = 0;
        u32 model = Objects(this)[i].mModelID;
        u32 anim = Objects(this)[i].mAnimID;
        if (model == kMidLotObjectResIDs[1]) {
            type = 1;
        } else if (model == kMidLotObjectResIDs[2]) {
            type = 2;
        } else if (model == kMidLotObjectResIDs[3]) {
            type = 3;
        } else if (model == kMidLotObjectResIDs[19]) {
            type = 19;
        } else if (model == kMidLotObjectResIDs[4]) {
            type = 4;
        } else if (model == kMidLotObjectResIDs[5]) {
            type = 5;
        } else if (model == kMidLotObjectResIDs[18]) {
            type = 18;
        } else if (model == kMidLotObjectResIDs[14]) {
            if (anim == 0x9F01DD09)
                type = 14;
            else if (anim == 0x3C575BA0)
                type = 15;
            else if (anim == 0xA18B50B3)
                type = 16;
            else if (anim == 0x2D704E83)
                type = 17;
            else
                type = 0;
        } else if (model == kMidLotObjectResIDs[6]) {
            if (anim == 0x44DF36DA)
                type = 6;
            else if (anim == 0x9C84F2FE)
                type = 7;
            else if (anim == 0xF208E9BF)
                type = 8;
            else
                type = 0;
        }
        mMidLotInstances[i] = MidLotInstanceFactory::InstanceOutOfLine()->CreateMidLotInstance(type, &Objects(this)[i]);
        mMidLotInstances[i]->mLevel = this;
        if (mMidLotInstances[i]->mData.mModel->mMdf.field_0x30) {
            mMidLotInstances[i]->mInstanceFlags |= 0x80000;
            ENodeList &receivers = mShadowReceivers;
            receivers.AddTail((u32)(EBaseInstance *)mMidLotInstances[i]);
        }
        if (mMidLotInstances[i]->mObjectType == 12) {
            int completed = GetNeighborhood()->GetGoalAndUnlockData()->IsCompleted(IGoalUnlock::kMotive, 0x11);
            mMidLotInstances[i]->mHidden = !completed;
        }
    }
    mOwnsMidLotInstances = 1;
    TreeBranchManager::GetManager()->SetLevel(this);
    mMidLotInitDone = true;
}
