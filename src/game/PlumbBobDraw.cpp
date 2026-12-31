#include "game/PlumbBob.h"
#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "engine/graphics/ERC.h"
#include "game/CameraDirector.h"
#include "game/animation/SAnimator2.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core2/cXPerson.h"

// PlumbBob::DrawShadow, which the game has inlined here.
static inline void DrawShadowInline(PlumbBob *marker, ERC *rc)
{
    rc->Lights(&marker->mLights);
    marker->mModel->mPos = marker->PhysicsGetPos();
    marker->mModel->DrawShadow(rc);
}

// The marker turns its first light so that it comes from the camera's side, and leaves out its shadow
// while the director has the camera.
void PlumbBob::Draw(ERC *rc)
{
    cXPerson *person = _globals.mPlayerPerson;
    if (person) {
        ESim *sim = (ESim *)person->mESimPerson;
        if (sim) {
            switch ((u32)sim->mPlumbBobState) {
            case 1:
            case 5:
            case 8:
                return;
            }
            switch (person->GetSimType()) {
            case 2:
            case 3:
            case 4:
                return;
            }
        }
    }
    if (!mFlags[0])
        return;
    if (!mModel)
        return;
    if (!mModel->mModel)
        return;
    ESimsCam *cam = _globals.mCam;
    mLights.mDirectional[0].mDirection = *cam->GetTarget() - cam->mEye;
    f32 x = -mLights.mDirectional[0].mDirection.y;
    mLights.mDirectional[0].mDirection.y = mLights.mDirectional[0].mDirection.x;
    mLights.mDirectional[0].mDirection.x = x;
    mLights.mDirectional[0].mDirection.z = PhysicsGetPos().z;
    Normalize(mLights.mDirectional[0].mDirection);
    if (!_globals.field_0x190 || !_globals.field_0x190->IsInControl())
        DrawShadowInline(this, rc);
    rc->Lights(&mLights);
    mModel->Draw(rc);
}
