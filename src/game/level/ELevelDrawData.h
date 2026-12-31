#ifndef GAME_LEVEL_ELEVELDRAWDATA_H
#define GAME_LEVEL_ELEVELDRAWDATA_H

#include "common/types.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"

// Wii: ELevelDrawData, what drawing the level passes around. The Dirty functions forget what
// was last sent, so the next draw sends it again.
class ELevelDrawData {
public:
    u8 pad_0x0[0x40];
    EMat4 mViewMatrix; // 0x40  EIStaticModel::DrawShadow goes back to it. Name ours
    u8 pad_0x80[0x18];
    ERC *mRC;          // 0x98
    class E3DWindow *mWindow; // 0x9c  what the sub-models' quad trees are tested against
    int mSortDisabled; // 0xa0  IsSortEnabled is true at 0. Name ours
    u32 pad_0xa4;
    ERShader *mShader; // 0xa8  ChangeShader; the Wii's offsets too. Name ours
    const EMat4 *mModelMatrix; // 0xac  ModelMatrix. Name ours
    const EMat4 *mSentViewMatrix; // 0xb0  ViewMatrix. Name ours
    class EAnimController *mAnimController; // 0xb4  AnimController: whose matrices were sent. Name ours
    ELights *mLights;  // 0xb8  Lights. Name ours

    // Wii's names; inlined on PS2.
    void ChangeShader(ERShader *shader, u32 a)
    {
        if (mShader != shader) {
            mShader = shader;
            shader->Select(mRC, a);
        }
    }
    // Its body is always the shader's own; the low bit marks the shader as set for a shadow.
    bool ChangeShaderShadow(ERShader *shader)
    {
        mShader = (ERShader *)((u32)shader | 1);
        shader->SelectForShadowMask(mRC);
        return true;
    }
    void DirtyShader()
    {
        EShader::m_gLastShaderSet = 0;
        mShader = 0;
    }
    void DirtyModelMatrix()
    {
        mModelMatrix = 0;
        mAnimController = 0;
    }
    void ForceModelMatrix(const EMat4 *matrix)
    {
        mModelMatrix = matrix;
        mAnimController = 0;
        mRC->ModelMatrices(matrix, 1);
    }
    void ModelMatrix(const EMat4 *matrix)
    {
        if (mModelMatrix != matrix) {
            mAnimController = 0;
            mModelMatrix = matrix;
            mRC->ModelMatrices(matrix, 1);
        }
    }
    void ViewMatrix(const EMat4 *matrix)
    {
        if (mSentViewMatrix != matrix) {
            mSentViewMatrix = matrix;
            mRC->ViewMatrix(matrix, 0, 0.0f);
        }
    }
    void Lights(ELights *lights)
    {
        if (mLights != lights) {
            mLights = lights;
            mRC->Lights(lights);
        }
    }
    // Sends a skeleton's matrices. The Wii's second argument is an int.
    void AnimController(class EAnimController *anim, int list);
    bool IsSortEnabled() const { return !mSortDisabled; }
    void DirtyViewMatrix() { mSentViewMatrix = 0; }
    void DirtyLights() { mLights = 0; }
};

#endif
