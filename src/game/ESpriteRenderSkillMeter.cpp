#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "common/EVec4.h"
#include "engine/graphics/ERC.h"
#include "game/ESpriteRenderInline.h"
#include "game/SkillMeterParams.h"
#include "game/interactor/CameraManager.h"

// Wii's three-float form, inlined on PS2.
static inline void PreScale(EMat4 &mat, f32 x, f32 y, f32 z)
{
    mat.PreScaleOutOfLine(EVec3(x, y, z));
}

// Wii: EVec4's operator= from an EVec3, which leaves w. Name ours.
static inline void SetXYZ(EVec4 &to, const EVec3 &from)
{
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}

// The meter over a Sim's head: its rim, and in it the part that is full, turned to the camera. A Sim
// that isn't the player's has a smaller one.
void ESpriteRender::DrawSkillMeter(ERC *rc)
{
    cXPerson *person = mObject->GetPerson();
    if (!person)
        return;
    EVec3 color;
    EVec3 outerColor;
    f32 size = UpdateSkillMeter(color, outerColor);
    if (size == 0.0f)
        return;
    if (mSkillMeterState == 10 || mSkillMeterState == 0 || mSkillMeterState == 7 || mSkillMeterState == 3
        || mSkillMeterState == 4)
        return;

    ELights lights;
    ELights outerLights;
    EVec3 head;
    ((SAnimator *)person->mAnimator)->GetBonePos((SAnimator::BoneIdx)2, head);
    ESimsCam *cam = _globals.GetCam();
    lights.mNumDirectional = 1;
    lights.mNumPoints = 0;
    lights.mAmbient = color;
    lights.mDirectional[0].mColor = color;
    lights.mDirectional[0].mDirection = *cam->GetTarget() - cam->mEye;
    f32 x = -lights.mDirectional[0].mDirection.y;
    lights.mDirectional[0].mDirection.y = lights.mDirectional[0].mDirection.x;
    lights.mDirectional[0].mDirection.x = x;
    lights.mDirectional[0].mDirection.z = head.z;
    Normalize(lights.mDirectional[0].mDirection);
    outerLights.mNumDirectional = 1;
    outerLights.mNumPoints = 0;
    outerLights.mAmbient = outerColor * 0.3f;
    outerLights.mDirectional[0].mColor = outerColor;
    outerLights.mDirectional[0].mDirection = lights.mDirectional[0].mDirection;

    EMat4 mat;
    EMat4 inner;
    ((SAnimator *)person->mAnimator)->GetBonePos((SAnimator::BoneIdx)2, head);
    mat.Id();
    SetXYZ(mat[3], head);
    mat.m[3][2] += SkillMeterParams::fTranslateZ + SkillMeterParams::fBobHeight;
    f32 scale = mMeterModel->mScale;
    if (_globals.mPlayerPerson != person)
        scale *= 0.6f;
    PreScale(mat, scale, scale, scale * size);
    inner = mat;
    PreScale(inner, 1.0f, 1.0f, mSkillMeterValue);
    inner.PreRotateZ(SkillMeterParams::fRotateZ);
    rc->Lights(&lights);
    rc->ModelMatrices(&inner, 1);
    mMeterModel->mSubModels[0].Draw(rc);
    rc->Lights(&outerLights);
    rc->ModelMatrices(&mat, 1);
    mMeterModel->mSubModels[1].Draw(rc);
}
