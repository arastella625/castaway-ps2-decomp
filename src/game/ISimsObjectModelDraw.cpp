#define CTILEPT_DECLARE_ONLY
#include "game/ISimsObjectModel.h"
#include "common/EGlobal.h"
#include "engine/resource/ERModel.h"
#include "game/animation/EParticleObj.h"
#include "game/CameraDirector.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/EOrderTableData.h"
#include "game/level/ERLevel.h"
#include "game/simulator/core/cXObject.h"

// EAnimController::GetNodeCount with the information passed in, so the member's offset folds.
static inline int GetNodeCount(const EAnimController::NodeInfo *info)
{
    return info ? info->GetSize() : 0;
}

// Draws the parts that need no order now, and puts the see-through ones, or all of them while
// the object fades, in the level's order table.
void ISimsObjectModel::Draw(ELevelDrawData &data)
{
    if (mData.field_0x30 && mLevel->mWallFadeState == 2)
        return;

    f32 fade = mFade;
    bool faded = fade < 1.0f;
    EOrderTableData entry;
    entry.SetDefaults();
    entry.mOwner = this;
    entry.mCallback = AnimOrderTableCallback;
    f32 height = *(f32 *)&entry.field_0x8[1]; // 0
    mData.field_0x10 = mData.mBoundSphere.mCenter;
    if (ShouldPlaceOnTerrain()
        && ERLevel::FindOuterLotIntersectionDown(mData.mBoundSphere.mCenter, 1000.0f, height,
                                                 (RaycastLastHit *)&pad_0x45c[0x60]))
        mData.field_0x10.z += height;
    int count = mData.mNumDigests;
    entry.mPos = &mData.field_0x10;

    int matsInDLs = mMatsInDLs;
    bool sent = false;
    Digest *digest = mData.mDigests;
    for (; count; count--, digest++) {
        if (digest->mSortKey != -1 && (digest->field_0x2 & 8))
            continue;
        entry.mPlayer = (int)digest->mDL;
        if (digest->mFlags & 0x20)
            entry.field_0x1c = (int)&mData.field_0x12c;
        else
            entry.field_0x1c = (int)&mData.mLights;
        entry.field_0x30[1] = (int)digest->mShader;
        if (!faded && !(digest->mFlags & 0x10000)) {
            if (!sent) {
                sent = true;
                if (mAnimMode) {
                    // Wii: ELevelDrawData::AnimController(EAnimController *, int).
                    EAnimController *controller = &mAnimController;
                    if (data.mAnimController != controller) {
                        data.mModelMatrix = 0;
                        data.mAnimController = controller;
                        EMat4 *matrices = controller->mNodeMatrices;
                        int nodes = GetNodeCount(mAnimController.mNodeInfo);
                        if (matsInDLs)
                            data.mRC->ModelMatrixList(matrices, nodes);
                        else
                            data.mRC->ModelMatrices(matrices, nodes);
                    }
                } else {
                    mAnimMatrix = mMatrix;
                    if (ShouldPlaceOnTerrain()) {
                        f32 ground;
                        mAnimMatrix = mMatrix;
                        if (ERLevel::FindOuterLotIntersectionDown(*(EVec3 *)mAnimMatrix.m[3], 1000.0f, ground,
                                                                  (RaycastLastHit *)pad_0x45c)) {
                            if (mObject)
                                mObject->SetElevation(ground * 16.0f);
                            mAnimMatrix.m[3][2] += ground;
                            data.ModelMatrix(&mAnimMatrix);
                        }
                    }
                    entry.field_0x18 = (int)&mAnimMatrix;
                    data.ModelMatrix(&mAnimMatrix);
                }
            }
            data.Lights((ELights *)entry.field_0x1c);
            data.ChangeShader(digest->mShader, 0);
            data.mRC->DisplayList(digest->mDL);
        } else {
            const EShaderDef &def = digest->mShader->GetShader()->mDef;
            entry.field_0x4 = def.mProperties & 0x7e00;
            entry.field_0x8[0] = def.mSortOffset;
            if (mAnimMode) {
                u32 anim = (u32)&mAnimController | matsInDLs;
                entry.field_0x30[0] = anim;
                entry.field_0x18 = anim;
                // BUG: copies the controller's own words, not a matrix (Wii too).
                mAnimMatrix = *(EMat4 *)anim;
            } else {
                mAnimMatrix = mMatrix;
                if (ShouldPlaceOnTerrain()) {
                    f32 ground;
                    if (ERLevel::FindOuterLotIntersectionDown(*(EVec3 *)mAnimMatrix.m[3], 1000.0f, ground,
                                                              (RaycastLastHit *)pad_0x45c)) {
                        if (mObject)
                            mObject->SetElevation(ground * 16.0f);
                        mAnimMatrix.m[3][2] += ground;
                        entry.field_0x18 = (int)&mAnimMatrix;
                    }
                }
                entry.field_0x18 = (int)&mAnimMatrix;
                entry.field_0x30[0] = 0;
            }
            InsertInOrderTable(entry);
        }
    }

    if (!_globals.field_0x17c && !_globals.mCameraDirector->IsInSocialModePlayerControlledCameraMode()) {
        u32 flags = mFlags;
        if (flags & 9) {
            bool selected = flags & 1;
            const EVec3 &at = *(EVec3 *)mAnimMatrix.m[3];
            EVec3 pos(at.x, at.y, at.z);
            DrawCursorHighLight(data.mRC, pos, selected);
            data.DirtyShader();
        }
    }

    if (!mParticles.IsEmpty()) {
        EMat4 mat;
        mat = mOrient;
        mat.m[3][2] += height;
        int direction = mObject ? mObject->GetData(1) : 0;
        f32 rotation = direction * 0.78539819f;
        for (NLIteratorPtrType *node = mParticles.Head(); node; node = node->mNext)
            mParticles.GetValue(node)->UpdateEffectPosAndAlphaFade(mAnimController, rotation, mat,
                                                                  &mData.field_0x10, fade);
    }
}
