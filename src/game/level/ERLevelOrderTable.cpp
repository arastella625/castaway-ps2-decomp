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

#ifdef NON_MATCHING
// 0x18C1E8 and 0x18C4E8: 0 words differ in either, but the rebuild can't link them. Each loads a
// constant of this file, and the game keeps "Unnamed Emitter" right after the two, so there is no
// zero byte for the comparison to end at. As extern constants the first one is 12 words off.
#include "common/EGlobal.h"
#include "engine/resource/ERModel.h"
#include "game/EHouse.h"
#include "game/level/EIStaticModel.h"
#include "game/level/ERLevel.h"

static const f32 kNoHit = 3.40282347e+38f;    // 0x4B1BC8

// Wii: RaycastLastHit::Reset, inlined on PS2.
static inline void Reset(RaycastLastHit *last)
{
    last->mModelID = 0xffffffff;
    last->mInstance = -1;
    last->field_0x8[0] = -1;
    last->field_0x8[1] = -1;
    last->field_0x8[2] = -1;
    last->field_0x14 = 0;
    last->mTimesDelayed = 0;
    last->mPosition.Set(0.0f, 0.0f, kNoHit);
    last->mValid = 1;
}

// The outer lots' pieces: the short list when there is one, or what the level has.
#define GET_OUTER_PIECE(piece, index)                        \
    EIStaticSubModel *piece = 0;                             \
    if (mNumInstances2af80) {                                \
        piece = (EIStaticSubModel *)mInstances2af84[index]; \
    } else {                                                 \
        EInstance *instance = mInstances[index];             \
        if (instance)                                        \
            piece = instance->GetStaticSubModel();           \
    }

// With a last hit the piece it was on is tried first.
bool ERLevel::FindOuterLotInteresection(EVec3 &from, EVec3 &dir, EVec3 &hit, f32 &distance, RaycastLastHit *last)
{
    if (!mNumInstances)
        return false;
    int first = field_0x2ad14 + field_0x2ad18;
    if (last) {
        EIStaticSubModel *model = 0;
        if (mNumInstances2af80) {
            model = (EIStaticSubModel *)mInstances2af84[0];
        } else {
            EInstance *instance = mInstances[first];
            if (instance)
                model = instance->GetStaticSubModel();
        }
        if (!model || !model->GetInstanceData()->mModel)
            return false;
        if (last->mModelID != model->GetInstanceData()->mModel->GetResId()) {
            Reset(last);
            last->mModelID = model->GetInstanceData()->mModel->GetResId();
        }
    }
    if (last && last->mInstance != -1) {
        GET_OUTER_PIECE(piece, last->mInstance)
        if (piece && RaycastIntersectionStaticSubModel(piece, from, dir, hit, distance, false, last))
            return true;
    }
    bool found = false;
    int count;
    int start;
    if (mNumInstances2af80) {
        count = mNumInstances2af80;
        start = 0;
    } else {
        count = mNumOuterLotInstances;
        start = first;
    }
    for (int i = start; i < count; i++) {
        GET_OUTER_PIECE(piece, i)
        if (piece && RaycastIntersectionStaticSubModel(piece, from, dir, hit, distance, true, last)) {
            found = true;
            if (last)
                last->mInstance = i;
        }
    }
    return found;
}

static const f32 kNoHeight = 3.40282347e+38f; // 0x4B1BCC

bool ERLevel::FindOuterLotIntersectionDown(const EVec3 &pos, f32 distance, f32 &height, RaycastLastHit *last)
{
    if (_globals.mHouse) {
        if (last) {
            bool same = false;
            if (last->mPosition.x == pos.x && last->mPosition.y == pos.y && last->mPosition.z != kNoHeight)
                same = true;
            else if (last->mPosition.x == 0.0f && last->mPosition.y == 0.0f && !last->mValid
                     && last->mPosition.x == pos.x && last->mPosition.y == pos.y)
                same = true;
            if (same && !last->mTimesDelayed) {
                if (last->mValid)
                    height = last->mPosition.z;
                return last->mValid;
            }
        }
        if (m_raycastThreshold && last) {
            if (m_raycastThisFrame >= m_raycastThreshold) {
                m_raycastThrottled++;
                last->mTimesDelayed++;
                if (last->mValid) {
                    height = last->mPosition.z;
                    last->mValid = 0;
                    return true;
                }
                return true;
            }
            if (m_raycastDelayed > 0 && !last->mTimesDelayed) {
                if (last->mValid) {
                    height = last->mPosition.z;
                    last->mValid = 0;
                    return true;
                }
                return true;
            }
            last->mTimesDelayed = 0;
            m_raycastThisFrame++;
        }
        EVec3 from(pos);
        from.z += distance;
        EVec3 dir(0.0f, 0.0f, -1.0f);
        EVec3 hit;
        f32 length;
        if (_globals.mHouse->mLevel->FindOuterLotInteresection(from, dir, hit, length, last)) {
            height = hit.z;
            if (last) {
                last->mPosition = hit;
                last->mValid = 1;
            }
            return true;
        }
        if (last) {
            if (last->mPosition.z == kNoHeight)
                last->mPosition.z = 0.0f;
            last->mPosition.x = pos.x;
            last->mPosition.y = pos.y;
            last->mValid = 0;
        }
    }
    return false;
}
#endif
