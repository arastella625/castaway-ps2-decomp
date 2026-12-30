#include "engine/graphics/ERC.h"
#include "engine/graphics/ESubModel.h"
#include "engine/resource/ERModel.h"
#include "game/animation/SAnimator2.h"
#include "game/level/EIStaticModel.h"

// Whether the controller hides a node: bit 3 of its state's last word. Name ours.
static inline u32 IsNodeHidden(EACNodeState *states, int node)
{
    return *(u32 *)((u8 *)states + node * 0x40 + 0x3c) & 8;
}

// Draws the model at once instead of through the level's order tables, less the parts whose node
// the controller hides.
void EIStaticModel::DrawImmediate(ERC *rc, EAnimController *anim)
{
    if (mData.mModel && !IsHidden()) {
        int count = mData.mModel->mSubModels.GetCount();
        ESubModel *subModel = 0;
        if (count)
            subModel = &mData.mModel->mSubModels[0];
        EACNodeState *states = 0;
        if (anim)
            states = anim->mStates.mNodes;
        for (int i = 0; i < count; i++, subModel++) {
            if ((int)subModel->field_0xc != -1 && states && IsNodeHidden(states, subModel->field_0xc))
                continue;
            int shaders = subModel->mShaders.GetCount();
            for (int j = 0; j < shaders; j++) {
                ESubModelShader &shader = subModel->mShaders[j];
                if (shader.mDL) {
                    shader.mShader->Select(rc, GetModifiableColor());
                    rc->SetMipMap(shader.mMipMapBias, 0);
                    rc->DisplayList(shader.mDL);
                }
            }
        }
    }
}

void EIStaticModel::DrawImmediateNoShader(ERC *rc, EAnimController *anim)
{
    if (mData.mModel && !IsHidden()) {
        int count = mData.mModel->mSubModels.GetCount();
        ESubModel *subModel = 0;
        if (count)
            subModel = &mData.mModel->mSubModels[0];
        EACNodeState *states = 0;
        if (anim)
            states = anim->mStates.mNodes;
        for (int i = 0; i < count; i++, subModel++) {
            if ((int)subModel->field_0xc != -1 && states && IsNodeHidden(states, subModel->field_0xc))
                continue;
            int shaders = subModel->mShaders.GetCount();
            ESubModelShader *shader = &subModel->mShaders[0];
            for (int j = 0; j < shaders; j++, shader++) {
                rc->SetMipMap(shader->mMipMapBias, 0);
                rc->DisplayList(shader->mDL);
            }
        }
    }
}
