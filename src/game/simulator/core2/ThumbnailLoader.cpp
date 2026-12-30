#include "game/simulator/core2/ThumbnailLoader.h"

#include "common/ReconBuffer.h"
#include "engine/graphics/ERShader.h"
#include "engine/graphics/ETexture.h"
#include "engine/utility/TextureUtils.h"
#include "game/simulator/core/ObjSelector.h"

// The 32 by 32 picture with its palette. Reading makes a texture for it and gives it to the
// selector; writing takes the selector's.
void ThumbnailLoader::DoStream(ReconBuffer *buffer, int version)
{
    ETexture *texture = 0;
    if (buffer->IsReading()) {
        texture = TextureUtils::CreateTexture8("*thumbnail1*", 0x20, 0x20, 0);
    } else {
        ERShader *shader = 0;
        mSelector->GetThumbnail(&shader);
        if (shader) {
            texture = shader->GetShader()->GetTexture(0);
            shader->DelRef();
        }
    }
    if (texture) {
        bool swizzled = TextureUtils::PrepareTextureForUpdateBegin(texture);
        if (buffer->IsReading())
            texture->UpdateBegin(2);
        else
            texture->UpdateBegin(1);
        int a, b;
        buffer->Recon8((s8 *)texture->UpdateMipLevel(0, a, b), 0x400);
        u8 *palette = (u8 *)texture->UpdatePalette();
        buffer->Recon8((s8 *)palette, 0x400);
        for (int i = 0; i < 0x100; i++) {
            palette[3] = palette[3] < 0x80 ? palette[3] : 0x80;
            palette += 4;
        }
        texture->UpdateEnd();
        TextureUtils::PostUpdateEnd(texture, swizzled);
        if (buffer->IsReading())
            mSelector->SetThumbnail(texture);
    }
}
