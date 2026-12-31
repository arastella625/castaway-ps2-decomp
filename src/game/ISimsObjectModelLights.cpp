#define CTILEPT_DECLARE_ONLY
#include "common/EVec3Length.h"
#include "common/FVec3.h"
#include "engine/graphics/ELights.h"
#include "engine/resource/ERModel.h"
#include "game/EHouse.h"
#include "game/GameData.h"
#include "game/ISimsObjectModel.h"
#include "game/interactor/CameraManager.h"
#include "game/level/EIDirLight.h"
#include "game/level/EIPointLight.h"
#include "game/level/EISpotLight.h"
#include "game/level/ERLevel.h"
#include "game/simulator/core/cXObject.h"

extern "C" f32 cosf(f32 x); // 0x35D600
extern "C" f32 sinf(f32 x); // 0x35D7F0
extern f32 _newlightint;    // 0x49ADA8  Wii's name

void ThisSide(u32 data, bool reset, s16 &id, s16 &sub);

// The lights of the model file follow the nodes of the animation. A node's state is 0x40 bytes: the
// position at 0x10, the light's colour, intensity and range from 0x28 on, and at 0x3c the flags that
// say which of them the clip sets.
void ISimsObjectModel::AnimateLights()
{
    const u8 *states = (const u8 *)mAnimController.mStates.mNodes;
    int count = mPointLights.GetCount();
    for (int i = 0; i < count; i++) {
        EILight *light = mPointLights[i];
        int node = mData.mModel->mLights[i].field_0x4;
        switch ((s16)mData.mModel->mLights[i].field_0x0) {
        case 0: {
            const u8 *state = states + node * 0x40;
            ((EIPointLight *)light)->SetPosition(*(const EVec3 *)(state + 0x10));
            if (*(const u32 *)(state + 0x3c) & 0x80) {
                ((EIPointLight *)light)->mFalloffStart = *(const f32 *)(state + 0x34);
                ((EIPointLight *)light)->mFalloffEnd = *(const f32 *)(state + 0x34) * 2.0f;
            }
            break;
        }
        case 1: {
            EMat4 mat;
            mAnimController.CalcNodeOrient(node, mat);
            EVec3 dir(((EIDirLight *)light)->mDir);
            mat.GetColumn(2, dir);
            ((EIDirLight *)light)->SetDir(dir);
            break;
        }
        }
        const u8 *state = (const u8 *)(node * 0x40 + (u32)states);
        if (*(const u32 *)(state + 0x3c) & 0x20)
            light->mColor = ((FVec3<u16> *)(state + 0x28))->GetEVec3();
        if (*(const u32 *)(state + 0x3c) & 0x40)
            light->mIntensity = *(const f32 *)(state + 0x30);
        light->RegisterThisSideFn((u32)mObject, ThisSide);
        light->Init();
    }
}

// Wii: ANGLE_DTOR; the constant is one step above pi / 180, as in WindTree.cpp.
static inline f32 ANGLE_DTOR(f32 degrees)
{
    return degrees * 0.0174532942f;
}

// The light an object's definition gives it: a lamp's bulb or a spotlight, where the model puts it.
void ISimsObjectModel::InitBulb()
{
    const ObjAnimDefList *defs = *(const ObjAnimDefList **)&mObject->GetDef()[0x60];
    const ObjBulbDef *bulb = defs->mBulb;
    if (bulb) {
        EMat4 orient;
        GetOrient(orient);
        switch (bulb->mType) {
        case 0: {
            EIPointLight *light = new EIPointLight;
            mBulb = light;
            light->mFalloffStart = bulb->mFalloffStart;
            light->mFalloffEnd = bulb->mFalloffEnd;
            EVec3 pos(bulb->mPos.x, bulb->mPos.y, bulb->mPos.z);
            light->SetPosition(orient * pos);
            light->mHasFalloff = true;
            light->field_0x80 = true;
            light->mFalloffStart = bulb->mFalloffStart;
            light->mFalloffEnd = bulb->mFalloffEnd;
            break;
        }
        case 1: {
            EISpotLight *light = new EISpotLight;
            mBulb = light;
            light->mInnerAngle = ANGLE_DTOR(bulb->mInnerAngle);
            light->mOuterAngle = ANGLE_DTOR(bulb->mOuterAngle);
            light->mFalloffStart = bulb->mFalloffStart;
            light->mFalloffEnd = bulb->mFalloffEnd;
            light->mDir.Set(bulb->mDir.x, bulb->mDir.y, bulb->mDir.z);
            light->mDir = orient.VectorRotate(light->mDir);
            Normalize(light->mDir);
            light->mPos.Set(bulb->mPos.x, bulb->mPos.y, bulb->mPos.z);
            light->mPos = orient * light->mPos;
            light->mHasFalloff = true;
            light->field_0x80 = true;
            light->mFalloffStart = bulb->mFalloffStart;
            light->mFalloffEnd = bulb->mFalloffEnd;
            break;
        }
        }
        mBulb->SetColor(EVec3(bulb->mRed * (1.0f / 255.0f), bulb->mGreen * (1.0f / 255.0f), bulb->mBlue * (1.0f / 255.0f)));
        mBulb->mEnabled = false;
        mBulb->SetIntensity(_newlightint);
        if (defs->field_0xc)
            mBulb->field_0x88 = this;
        else
            mBulb->field_0x88 = 0;
    }
    if (mBulb) {
        mBulb->RegisterThisSideFn((u32)mObject, ThisSide);
        mHouse->GetRLevel()->InsertLight(mBulb);
    }
}

static inline void NormalizeYZ(EVec3 &v)
{
    f32 x = v.x;
    f32 length = fastsqrtf(v.y * v.y + v.z * v.z);
    if (length != 0.0f) {
        f32 scale = 1.0f / length;
        v.x = x;
        v.y *= scale;
        v.z *= scale;
    }
}

#define MAX(a, b) ((a) >? (b))

// A highlighted object's lights: its own first light made brighter, or lights from the two sides of
// the camera where it has none, and one from above.
void ISimsObjectModel::BlendHighlights(ELights *lights, bool *highlighted)
{
    f32 turn = -ANGLE_DTOR(_gd.GetPlayerCamera()->GetRotAng());
    f32 side = ANGLE_DTOR(45.0f);
    int count = lights->mNumDirectional;
    f32 red, green, blue;
    if (count >= 1) {
        red = MAX(0.8f, lights->mDirectional[0].mColor.x * 1.6f);
        green = MAX(0.7f, lights->mDirectional[0].mColor.y * 1.5f);
        blue = MAX(0.7f, lights->mDirectional[0].mColor.z * 1.5f);
    } else {
        f32 angle = turn + side;
        red = 0.8f;
        green = 0.7f;
        blue = 0.7f;
        f32 c = cosf(angle);
        f32 s = sinf(angle);
        lights->mDirectional[0].mDirection.x = s;
        lights->mDirectional[0].mDirection.y = c;
        lights->mDirectional[0].mDirection.z = -0.2f;
        Normalize(lights->mDirectional[0].mDirection);
    }
    lights->mDirectional[0].mColor.x = red;
    lights->mDirectional[0].mColor.y = green;
    lights->mDirectional[0].mColor.z = blue;
    if (count < 2) {
        f32 angle = turn - side;
        f32 c = cosf(angle);
        f32 s = sinf(angle);
        lights->mDirectional[1].mDirection.x = s;
        lights->mDirectional[1].mDirection.y = c;
        lights->mDirectional[1].mDirection.z = -0.2f;
        Normalize(lights->mDirectional[1].mDirection);
    }
    lights->mDirectional[1].mColor.x = 0.7f;
    lights->mDirectional[1].mColor.y = 0.8f;
    lights->mDirectional[1].mColor.z = 0.7f;
    if (lights->mNumDirectional < 3) {
        lights->mDirectional[2].mColor.x = 0.3f;
        lights->mDirectional[2].mColor.y = 0.3f;
        lights->mDirectional[2].mColor.z = 0.6f;
        lights->mDirectional[2].mDirection.x = 0.0f;
        lights->mDirectional[2].mDirection.y = 0.0f;
        lights->mDirectional[2].mDirection.z = 1.0f;
        NormalizeYZ(lights->mDirectional[2].mDirection);
        lights->mNumDirectional = 3;
    }
}
