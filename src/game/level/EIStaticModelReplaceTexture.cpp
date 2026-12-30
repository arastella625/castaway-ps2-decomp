#include "common/StringFunctions.h"
#include "engine/graphics/ERShader.h"
#include "engine/graphics/ESubModel.h"
#include "engine/resource/ERModel.h"
#include "engine/resource/ERTexture.h"
#include "game/cas/CasUtils.h"
#include "game/level/EIStaticModel.h"

// Whether the shader has several states. The game tests the bit twice, here and in
// HasExtraTextures. Name ours.
static inline bool HasStates(ERShader *shader) { return (shader->mFlags & 2) != 0; }

// Gives every single-state shader of the model a copy of its own with another texture: altTexture
// for the shader with the id asked for, texture for the rest. pass says which of the copy's textures
// change: 1 the second, 2 both, anything else the first.
void EIStaticModel::ReplaceBaseTexture(ERTexture *texture, u32 shaderId, ERTexture *altTexture,
                                       ERenderPassReplaceTexture pass)
{
    if (!mData.mModel || !texture)
        return;
    DigestGeomShaderPtr *digest = mData.mDigests;
    if (!digest)
        return;
    int numSubModels = mData.mModel->mSubModels.GetCount();
    int numShaders;
    int i, j;
    for (i = 0; i < numSubModels; i++) {
        ESubModel &subModel = mData.mModel->mSubModels[i];
        numShaders = subModel.mShaders.GetCount();
        for (j = 0; j < numShaders; j++) {
            ESubModelShader &subShader = subModel.mShaders[j];
            ERShader *shader = digest->mShader;
            bool useAlt = false;
            if (!shader)
                continue;
            if (HasStates(shader))
                continue;
            if (shader->HasExtraTextures())
                continue;
            ERTexture *current = shader->mTextures[0];
            if (subShader.mShaderId == shaderId) {
                useAlt = true;
                if (current && current->field_0x8 == altTexture->field_0x8)
                    continue;
            } else {
                if (current && current->field_0x8 == texture->field_0x8)
                    continue;
            }

            // An id no loaded shader has: up to a hundred names, then once more after a clean-up.
            char name[12];
            u32 cleanUps = 0;
            u32 number = 2;
            Snprintf(name, sizeof(name), "clone%i", 1);
            name[11] = 0;
            u32 id = EChecksum::ComputeSymbol(name, shader->field_0x8);
            while (_shaderman.IsLoaded(id)) {
                if (number >= 100) {
                    if (cleanUps >= 1) {
                        cleanUps++;
                        break;
                    }
                    _shaderman.FreeUnreferencedResources();
                    cleanUps++;
                    number = 1;
                }
                Snprintf(name, sizeof(name), "clone%i", number++);
                id = EChecksum::ComputeSymbol(name, shader->field_0x8);
            }
            if (cleanUps > 1)
                return;

            ERShader *clone = shader->Clone(id);
            if (!clone)
                continue;
            _shaderman.AddResource(clone, id);
            clone->AddRef();
            if (subShader.mShader)
                subShader.mShader->DelRef();
            subShader.mShader = clone;
            digest->mShader->DelRef();
            digest->mShader = clone;
            if (useAlt) {
                if (pass == 1) {
                    clone->ReplaceTexture(altTexture, 1);
                } else if (pass == 2) {
                    clone->ReplaceTexture(altTexture, 0);
                    clone->ReplaceTexture(altTexture, 1);
                } else {
                    clone->ReplaceTexture(altTexture, 0);
                }
            } else {
                if (pass == 1) {
                    clone->ReplaceTexture(texture, 1);
                } else if (pass == 2) {
                    clone->ReplaceTexture(texture, 0);
                    clone->ReplaceTexture(texture, 1);
                } else {
                    clone->ReplaceTexture(texture, 0);
                }
            }
            digest++;
        }
    }
}
