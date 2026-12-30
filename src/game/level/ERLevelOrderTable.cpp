#include "engine/graphics/EInstance.h"
#include "game/animation/SAnimator2.h"
#include "game/level/EIStaticModel.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/EMidLotInstance.h"
#include "game/level/EOrderTableData.h"
#include "game/level/ERLevel.h"

inline void ELevelDrawData::AnimController(EAnimController *anim, int list)
{
    if (mAnimController != anim) {
        mModelMatrix = 0;
        mAnimController = anim;
        const EMat4 *matrices = anim->GetNodeMatrices();
        int count = anim->GetNodeCount();
        if (list)
            mRC->ModelMatrixList(matrices, count);
        else
            mRC->ModelMatrices(matrices, count);
    }
}

// Draws one entry of the frame's list, after sending what it needs that the entry before it did
// not have: its matrices, its lights and how far it is faded. field_0x30's low bit asks for the
// matrices as a list, the rest is the animation controller.
void ERLevel::DrawOrderTableEntry(EOrderTableData *entry, ERC *rc)
{
    if (entry->field_0x30[2] & 4) {
        entry->mCallback(*(ELevelDrawData *)mDrawData, entry);
        return;
    }
    if ((entry->mCallback != EIStaticModel::AnimOrderTableCallback
         && entry->mCallback != EMidLotInstance::MidlotOrderTableCallback)
        || !entry->field_0x30[0]) {
        if (entry->field_0x18)
            ((ELevelDrawData *)mDrawData)->ModelMatrix((const EMat4 *)entry->field_0x18);
    } else {
        ((ELevelDrawData *)mDrawData)->AnimController((EAnimController *)((u32)entry->field_0x30[0] & ~1u), entry->field_0x30[0] & 1);
    }
    ((ELevelDrawData *)mDrawData)->Lights((ELights *)entry->field_0x1c);
    if (entry->field_0x30[2] & 4)
        rc->SetAlpha(entry->field_0x24);
    else
        rc->SetAlpha(((EInstance *)entry->mOwner)->mFade);
    m_drawingOrderTable = true;
    entry->mCallback(*(ELevelDrawData *)mDrawData, entry);
    m_drawingOrderTable = false;
}

void ERLevel::DeallocateSub()
{
    mShadowCasters.RemoveAll();
    mShadowReceivers.RemoveAll();
    int i;
    for (i = mNumInstances2af80 - 1; i >= 0; i--) {
        mInstances2af84[i]->SafeDelete();
        mInstances2af84[i] = 0;
    }
    mNumInstances2af80 = 0;
    for (i = mNumRoofs - 1; i >= 0; i--) {
        mRoofs[i]->SafeDelete();
        mRoofs[i] = 0;
    }
    mNumRoofs = 0;
    for (i = mNumInstances2adec - 1; i >= 0; i--) {
        mInstances2adf0[i]->SafeDelete();
        mInstances2adf0[i] = 0;
    }
    mNumInstances2adec = 0;
    for (i = mNumInstances2afac - 1; i >= 0; i--) {
        mInstances2afb0[i]->SafeDelete();
        mInstances2afb0[i] = 0;
    }
    mNumInstances2afac = 0;
}

void WallPostCollection::Update()
{
    for (int i = 0; i < mNumPosts; i++) {
        if (mPosts[i])
            mPosts[i]->Update();
    }
}
