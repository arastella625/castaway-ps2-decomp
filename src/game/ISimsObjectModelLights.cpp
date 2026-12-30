#include "common/EVec3.h"
#include "common/FVec3.h"
#include "engine/resource/ERModel.h"
#include "game/ISimsObjectModel.h"
#include "game/level/EIDirLight.h"
#include "game/level/EIPointLight.h"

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
