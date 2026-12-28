#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/resource/ERModel.h"
#include "game/animation/SAnimator2.h"
#include "game/cas/SimModelTSC6.h"
#include "game/cas/SimRenderer.h"
#include "game/level/EIStaticModel.h"

void SimRenderer::MorphParts(SimModelTSC6 *model, bool all)
{
    for (u32 part = model->GetBodyPartStart(); part < (u32)model->GetBodyPartEnd(); part++) {
        if (model->GetModelPart((Character::eBodyPart)part)
            && model->GetModelPart((Character::eBodyPart)part)->mData.mModel) {
            if (model->BodyPartCanBeMorphedByMorphTargets((Character::eBodyPart)part) && !all)
                continue;
            model->GetModelPart((Character::eBodyPart)part)->mData.mModel->ResetStripsMorph();
            model->GetModelPart((Character::eBodyPart)part)->mData.mModel->ApplyLatticesToStripsMorph();
            model->GetModelPart((Character::eBodyPart)part)->mData.mModel->ApplyMorphTargetsToStripsMorph();
            model->GetModelPart((Character::eBodyPart)part)->mData.mModel->BuildDisplayListStripsMorph();
        }
    }
}

// Every part with the one shader (the shadow's, say), or with whatever is selected.
void SimRenderer::RenderNoShader(ERC *erc, SimModelTSC6 *model, const EAnimController &controller,
                                 EShader *shader, EMat4 *matrices, u32 count, bool all)
{
    if (shader)
        shader->Select(erc, 0);
    MorphParts(model, all);
    erc->ModelMatrixList(matrices, count);
    controller.SetVertexMorphWeights(erc);
    for (u32 i = 0; i < (u32)model->GetNumRenderableBodyParts(); i++) {
        Character::eBodyPart part = model->GetBodyPartInRenderOrder(i);
        if (model->GetModelPart(part))
            model->GetModelPart(part)->DrawImmediateNoShader(erc, 0);
    }
}
