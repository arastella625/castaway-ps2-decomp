// CTilePt.h's inlines have a copy of their own, which this file calls.
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/CameraManager.h"
#include "common/EGlobal.h"
#include "game/CameraDirector.h"
#include "game/ESimsCamMath.h"
#include "game/GameData.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core2/cXPerson.h"

using namespace InteractorModule;

// Puts what the camera looks at on the player's Sim or, while the player steers, only pulls it
// along far enough to keep the cursor in the first quad and the Sim in the second.
void ESimsCam::CenterOnSelectedSim()
{
    if (!_globals.mPlayerPerson)
        return;
    if (!InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1))
        return;
    EVec3 pos;
    ((SAnimator2 *)_globals.mPlayerPerson->mAnimator)->GetBonePos((SAnimator::BoneIdx)2, pos);
    pos.z = 0.0f;
    f32 ground = pos.z;
    if (pos.x * pos.x + pos.y * pos.y < 0.5f) {
        pos = _globals.mPlayerPerson->GetCTilePt().GetEVec3M();
        pos.z = ground;
    }
    if (field_0x744) {
        if (!(_globals.mCameraDirector && _globals.mCameraDirector->IsInControl()) && _gd.mDrawGameStates) {
            bool followSim = true;
            Interactor *interactor = InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
            if (interactor && s_newControlParms.mFollowCursor) {
                pos = *interactor->GetPosOutOfLine();
                pos.z = 0.0f;
                if (!GetQuad(0).IsInQuad(&pos)) {
                    EVec3 inside(pos);
                    if (GetQuad(0).PinToQuad(&inside)) {
                        EVec3 move = pos - inside;
                        move *= s_newControlParms.mFollowRate;
                        mTarget += move;
                        f32 maxX = (f32)gFixedWorld->GetYSize() - 1.0f;
                        f32 maxY = (f32)gFixedWorld->GetXSize() - 1.0f;
                        mTarget[0] = mTarget[0] >= 1.0f ? (mTarget[0] <= maxX ? mTarget[0] : maxX) : 1.0f;
                        mTarget[1] = mTarget[1] >= 1.0f ? (mTarget[1] <= maxY ? mTarget[1] : maxY) : 1.0f;
                    }
                }
                mCursorPos = pos;
                followSim = false;
            }
            if (followSim && s_newControlParms.mFollowSim) {
                if (!GetQuad(1).IsInQuad(&pos)) {
                    EVec3 inside(pos);
                    GetQuad(1).PinToQuad(&inside);
                    EVec3 move = pos - inside;
                    if (Mag(move) > 0.0f) {
                        move *= s_newControlParms.mFollowRate;
                        mTarget += move;
                    }
                }
                mCursorPos = pos;
            }
        } else {
            mTarget = pos;
        }
    } else {
        f32 maxX = gFixedWorld->GetYSize() - 1;
        f32 maxY = gFixedWorld->GetXSize() - 1;
        if (pos[0] >= 1.0f && pos[0] <= maxX && pos[1] >= 1.0f && pos[1] <= maxY) {
            mTarget = pos;
            mTarget.z = mSimHeightOverWater + mParams->GetLookatHeight();
        } else {
            if (mMode == (CameraMode)1)
                mMode = mPrevMode;
            return;
        }
    }
    UpdateWin();
}
