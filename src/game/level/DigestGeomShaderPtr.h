#ifndef GAME_LEVEL_DIGESTGEOMSHADERPTR_H
#define GAME_LEVEL_DIGESTGEOMSHADERPTR_H

#include "common/types.h"
#include "engine/graphics/ERShader.h"

// Wii: DigestGeomShaderPtr, one shader of a placed model with the display list it draws. The
// instances' BuildDigests make one for every shader of every sub-model.
class DigestGeomShaderPtr {
public:
    u16 mSortKey;      // 0x00  the sub-model's field_0xc. Name ours
    u16 field_0x2;     // 0x02  always 0
    ERShader *mShader; // 0x04  holds a reference
    int mFlags;        // 0x08  the shader's properties, by UpdateShaderFlags. Name ours
    class EDL *mDL;    // 0x0c  Wii: ESubModelShader::GetDisplayList

    // Wii: IsAlphaShader__10EShaderDefCFv and IsAlphaPass__20EShaderRenderPassDefCFv, inlined on
    // PS2. Bit 6 of field_0xc is the alpha blend, and field_0xf's fields are its factors.
    static bool IsAlphaShader(const EShaderDef &def)
    {
        const EShaderRenderPassDef &pass = def.mPasses[0];
        return ((u16)pass.field_0xc & 0x40) &&
               ((pass.field_0xf & 3) == 1 || ((pass.field_0xf >> 2) & 3) == 1 || pass.field_0xf >> 6 == 1);
    }
    // Wii's name, which takes a bool & that nothing reads.
    void UpdateShaderFlags()
    {
        EShader *shader = mShader->GetShader();
        mFlags = shader->mDef.mProperties;
        if (IsAlphaShader(shader->mDef) && !(mFlags & 0x1000))
            mFlags |= 0x10000;
    }
};
STATIC_ASSERT(DigestGeomShaderPtr_size, sizeof(DigestGeomShaderPtr) == 0x10);

#endif
