#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "game/animation/SAnimator2.h"
#include "game/cas/CasUtils.h"
#include "game/cas/SimModelTSC6.h"
#include "game/cas/SimRenderer.h"
#include "game/level/EIStaticModel.h"

// The third bool has no use here.
void SimRenderer::Render(ERC *erc, SimModelTSC6 *model, const EAnimController &controller, EShader *shader,
                         const EMat4 *matrices, u32 count, bool morphAll, bool draw, bool)
{
    if (shader)
        shader->Select(erc, 0);
    MorphParts(model, morphAll);
    erc->ModelMatrixList(matrices, count);
    controller.SetVertexMorphWeights(erc);
    for (u32 i = 0; i < (u32)model->GetNumRenderableBodyParts(); i++) {
        Character::eBodyPart part = model->GetBodyPartInRenderOrder(i);
        EIStaticModel *instance = model->GetModelPart(part);
        if (instance && draw)
            instance->DrawImmediate(erc, 0);
    }
}

// Only the parts whose models are the ones given, by body part.
void SimRenderer::Render(ERC *erc, SimModelTSC6 *model, const EIStaticModel **models,
                         const EAnimController &controller, EShader *shader, const EMat4 *matrices, u32 count)
{
    if (shader)
        shader->Select(erc, 0);
    MorphParts(model, true);
    erc->ModelMatrixList(matrices, count);
    controller.SetVertexMorphWeights(erc);
    for (u32 i = 0; i < (u32)model->GetNumRenderableBodyParts(); i++) {
        Character::eBodyPart part = model->GetBodyPartInRenderOrder(i);
        int index = CasUtils::GetBodyPartIndex(part);
        if (models[index] && models[index] == model->GetModelPart(part))
            model->GetModelPart(part)->DrawImmediate(erc, 0);
    }
}
