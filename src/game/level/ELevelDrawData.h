#ifndef GAME_LEVEL_ELEVELDRAWDATA_H
#define GAME_LEVEL_ELEVELDRAWDATA_H

#include "common/types.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"

// Wii: ELevelDrawData, what drawing the level passes around. The Dirty functions forget what
// was last sent, so the next draw sends it again.
class ELevelDrawData {
public:
    u8 pad_0x0[0x98];
    ERC *mRC;          // 0x98
    u32 pad_0x9c[3];
    ERShader *mShader; // 0xa8  ChangeShader; the Wii's offsets too. Name ours
    int field_0xac;    // 0xac
    int field_0xb0;    // 0xb0
    int field_0xb4;    // 0xb4
    int field_0xb8;    // 0xb8

    // Wii's names; inlined on PS2.
    void ChangeShader(ERShader *shader, u32 a)
    {
        if (mShader != shader) {
            mShader = shader;
            shader->Select(mRC, a);
        }
    }
    void DirtyShader()
    {
        EShader::m_gLastShaderSet = 0;
        mShader = 0;
    }
    void DirtyModelMatrix()
    {
        field_0xac = 0;
        field_0xb4 = 0;
    }
    void DirtyViewMatrix() { field_0xb0 = 0; }
    void DirtyLights() { field_0xb8 = 0; }
};

#endif
