#include "game/ERoom.h"

void WallFadeParms::Validate()
{
    if (field_0x18 < mNear)
        field_0x1c = mNear;
    if (mFar < mNear)
        mFar = mNear;
    mRange = mFar - mNear;
    mInvRange = 1.0f / mRange;
}

#ifdef NON_MATCHING
#include "common/EGlobal.h"
#include "common/EVec2.h"
#include "common/EVec3Length.h"
#include "common/EVec4.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/utility/Fade.h"
#include "game/CameraDirector.h"
#include "game/GameData.h"
#include "game/interactor/CameraManager.h"
#include "game/interactor/Interactor.h"
#include "game/interactor/InteractorManager.h"
#include "game/level/EIStaticModel.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/statemachine/ELiveMode.h"

// Wii's name. What fades out of the camera's way: whatever stands between the camera and a line
// across the view through the player's point. While a camera animation runs, the line goes through
// the animation's place, or from there to the object the Sim uses if that is within 2 units.
// The logic is complete. 4 of 458 words differ, one swap: across's x and y are loaded after the
// offset's in the comparison near the end, where the game loads them first. With them first, the
// game's y is in f1 and the sum in f2, and ours are the other way round. Tried: the products as an
// inline function with either operand first, both points as EVec3 temporaries in every member order,
// one temporary for both, either sum first or inside the condition, and 250 random orders of the
// single steps.
void SetupInterestFade()
{
    bool letterBox = _globals.field_0x190 && _globals.field_0x190->GetLetterBox();
    bool enabled = !(_gd.mLoadInfo && _gd.mLoadInfo->GetIntroCameraState()) && !letterBox;
    g_pyramidFade.SetEnabled(enabled);
    g_lineFade.SetEnabled(enabled);
    g_interestFade.Enable(enabled);
    g_pyramidFade.SetInstantFade(false);
    ESimsCam *cam = _globals.mCam;
    if (_globals.mEnable3dWallFade && cam) {
        const EVec3 &eye = cam->GetEye();
        const EVec3 &fadeEye = eye;
        if (InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, 0))
            ERoom::s_wallFadeParms = &ERoom::s_wallFadeParmsDC;
        else
            ERoom::s_wallFadeParms = &ERoom::s_wallFadeParmsClassic;
        ERoom::s_wallFadeParms->Validate();
        const WallFadeParms *parms = ERoom::s_wallFadeParms;
        g_interestFade.SetParms(parms->field_0x1c, parms->field_0x18, parms->mRange, parms->mNear, parms->mInvRange,
                                parms->field_0x10, parms->field_0xc, parms->field_0x14, parms->field_0x28, 3);
        g_interestFade.SetEye(fadeEye);
        g_interestFade.SetUp(_globals.mCam->GetWin()->mCamera[1]);
        const InteractorModule::InteractorInfo &info =
            InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractorInfo(0);
        EVec3 center(info.pos.x, info.pos.y, info.extents.y);
        f32 half = info.extents.x * 0.5f;
        const EVec3 &look = cam->GetWin()->mDirection;
        EVec3 across(look.y, -look.x, 0.0f);
        if (across.x * across.x + across.y * across.y > 0.0f)
            NormalizeXY(across);
        EVec2 start(center.x - across.x * half, center.y - across.y * half);
        EVec2 end(center.x + across.x * half, center.y + across.y * half);
        EIStaticModel *object = 0;
        EIStaticModel *container = 0;
        bool pointTest = true;
        cXPerson *person = _globals.GetSelectedPerson();
        if (person) {
            Interaction *action = person->GetCurrentAction();
            cXObject *target = action->GetIconObject();
            if (!target)
                target = action->GetStackObjectOutOfLine();
            if (target) {
                object = (EIStaticModel *)target->GetISimInstance();
                cXObject *holder = target->GetContainer();
                if (holder)
                    container = (EIStaticModel *)holder->GetISimInstance();
            }
            CameraDirector *director = _globals.mCameraDirector;
            if (director && director->IsInControl()) {
                g_pyramidFade.SetExcludeFromFadeHeight(0.25f);
                const EMat4 *offset = director->GetOffsetMatrix();
                if (offset && object) {
                    const EBound3 *box = object->GetBounds();
                    EVec2 objectPos((box->mMax.x + box->mMin.x) * 0.5f, (box->mMax.y + box->mMin.y) * 0.5f);
                    EVec2 offsetPos(offset->m[3][0], offset->m[3][1]);
                    if (CallFabsf(objectPos.x - offsetPos.x) <= 2.0f && CallFabsf(objectPos.y - offsetPos.y) <= 2.0f) {
                        pointTest = false;
                        EVec3 flat;
                        flat.z = 0.0f;
                        flat.x = offsetPos.x;
                        flat.y = offsetPos.y;
                        f32 offsetAcross = across.x * flat.x + across.y * flat.y;
                        f32 objectAcross = across.x * objectPos.x + across.y * objectPos.y;
                        if (objectAcross < offsetAcross) {
                            start = objectPos;
                            end = offsetPos;
                        } else {
                            start = offsetPos;
                            end = objectPos;
                        }
                        center.x = (start.x + end.x) * 0.5f;
                        center.y = (start.y + end.y) * 0.5f;
                    }
                } else if (offset) {
                    EVec2 offsetPos(offset->m[3][0], offset->m[3][1]);
                    center.x = offsetPos.x;
                    center.y = offsetPos.y;
                    start.Set(center.x - across.x * half, center.y - across.y * half);
                    end.Set(center.x + across.x * half, center.y + across.y * half);
                }
            } else {
                g_pyramidFade.SetExcludeFromFadeHeight(1.5f);
            }
            g_pyramidFade.SetAlphaMin(0.5f);
        }
        g_pyramidFade.mObject = object;
        g_pyramidFade.mContainer = container;
        g_pyramidFade.SetPointTest(pointTest);
        g_pyramidFade.SetSimPos(center);
        EVec3 corners[4];
        corners[0] = EVec3(start.x, start.y, 0.0f);
        corners[1] = EVec3(end.x, end.y, 0.0f);
        corners[2] = EVec3(end.x, end.y, center.z);
        corners[3] = EVec3(start.x, start.y, center.z);
        g_pyramidFade.Setup(eye, corners);
        g_lineFade.Setup(eye, EVec3(center.x, center.y, 0.5f));
        g_heightFade.Setup(eye);
        g_interestFade.SetInterest(g_heightFade.GenerateAdjustedInterestPt(eye, center));
    } else {
        g_interestFade.Enable(false);
    }
}
#endif
