// Split from CasSimRenderer.cpp: one frame of a Create-a-Sim Sim, its update and its drawing.
#include "game/cas/CasSimRenderer.h"

#include "common/EGlobal.h"
#include "engine/graphics/ERC.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/cas/CasMediator.h"
#include "game/cas/CasScene.h"
#include "game/cas/SimRenderer.h"
#include "game/level/EMidLotInstance.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"

extern u32 _framecount; // 0x49FDB8

void CasSimRenderer::Update(f32 dt)
{
    if (!mMediator || !mMediator->GetScene())
        return;
    if (!mMediator->GetCAFTarget()) {
        if (!mMediator->GetNavTarget() || !mMediator->GetNavTarget()->HasCharacterInSlot(mId))
            return;
    }
    UpdateQueuedOperation();
    UpdateClothingChange();
    DoSoundEvents(dt);

    u32 place;
    if (!mMediator->GetCAFTarget()) {
        CASTargetTSC6 *target = mMediator->GetNavTarget()->GetCASTarget();
        if (target) {
            if (target->IsViewingMirror()) {
                place = 0;
            } else {
                place = mPositionNum + 1;
                mFlags.setFlag(1, true);
            }
        } else {
            place = 0;
        }
    } else {
        place = mPositionNum + 1;
        mFlags.setFlag(1, true);
    }
    if (!mFlags[1]) {
        CasScene *scene = mMediator->GetScene();
        if (scene)
            scene->GetObjectPosition(place, field_0xd4, field_0xf0);
    }
    if (!mFlags[5]) {
        // The right stick turns the Sim.
        u32 filter = mMediator->GetControllerFilterId(0);
        EController *controller = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        f32 angle = controller->GetStick(1, 0, filter);
        if (angle != 0.0f) {
            angle = angle * 2.0f;
            angle = angle * (_dt * 45.0f);
            angle += mRotation * 57.295776f;
            if (angle > 360.0f)
                angle -= 360.0f;
            else if (angle < 0.0f)
                angle += 360.0f;
            mRotation = angle * 0.017453294f;
        }
    }
    if (!CheckPending()) {
        if (mFlags[2] && mAnimController.IsTrackAnimComplete((eTrackFlags)0x20000))
            SelectNextStandingAnimation();
        if (!mAnimationsFrozen)
            mAnimController.Update(0, 0, EVec3(1.0f));
    }
}

static inline int GetNodeCount(const EAnimController::NodeInfo *info)
{
    return info ? info->GetSize() : 0;
}
static inline EMat4 *GetNodeMatrices(EAnimController &c) { return c.mNodeMatrices; }

void CasSimRenderer::Draw(ERC *erc)
{
    if (!mMediator || !mMediator->GetScene())
        return;
    if (!mMediator->GetCAFTarget()) {
        if (!mMediator->GetNavTarget() || !mMediator->GetNavTarget()->HasCharacterInSlot(mId))
            return;
    }
    if (mFlags[1]) {
        mAnimController.Compute(*mBaseOrient, _framecount);
    } else {
        EVec3 rotation(0.0f, 0.0f, field_0xf0 + mRotation);
        EMat4 orient;
        EAnimController::CalcOrientMatrix(field_0xd4, rotation, field_0xe0, orient);
        mAnimController.Compute(orient, _framecount);
    }
    int count = GetNodeCount(mAnimController.mNodeInfo);
    EMat4 *matrices = GetNodeMatrices(mAnimController);
    if (!matrices || !count)
        return;
    erc->ModelMatrixList(matrices, count);
    if (mFlags[3]) {
        CasScene *scene = mMediator->GetScene();
        if (scene)
            scene->ApplyLighting(erc, field_0xd4, true);
        SimRenderer::Render(erc, mModel, mAnimController, 0, matrices, count, true, true, true);
        if (mProp) {
            EMat4 orient;
            orient.Id();
            mAnimController.CalcNodeOrient(mPropBone, orient);
            mProp->SetDrawMatrix(orient);
            mProp->Draw(erc);
        }
    }
}
