#include "game/simulator/core/ObjSelector.h"

#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETexture.h"
#include "engine/resource/EResourceAlloc.h"
#include "engine/utility/TextureUtils.h"
#include "game/simulator/core/CatalogResourceImpl.h"
#include "game/simulator/objectdata/ObjectDataObjDefinition.h"

// The 0x20 bytes at 0x1c are an ObjectDataObjDefinition, which ObjSelector.h can't include; its
// definition is the field the header calls mDefinition.
static inline ObjectDataObjDefinition &DefinitionOf(ObjSelector *selector)
{
    return *(ObjectDataObjDefinition *)selector->pad_0x1c;
}

static inline s16 WordOf(ObjectDataObjDefinition &definition, int index)
{
    return ((const s16 *)definition.mDefinition)[index];
}

static inline int GuidOf(ObjectDataObjDefinition &definition)
{
    return ((const int *)definition.mDefinition)[0x1c / 4];
}

// Wii's name.
CatalogResource *CatalogResource::CreateInstance()
{
    return new CatalogResourceImpl;
}

// Wii's name. A type of kind 1 whose first type attribute is from 2000 to 2063 has that entry of
// its file, the rest the one their definition names.
CatalogResource *ObjSelector::GetSelectorCatalogResource()
{
    if (mCachedCatalogResource == 0) {
        s16 id = 0;
        if (WordOf(DefinitionOf(this), 9) == 1 && CountTypeAttributes() && GetTypeAttributes()[0] >= 2000
            && GetTypeAttributes()[0] <= 2063)
            id = GetTypeAttributes()[0];
        if (id == 0)
            id = WordOf(DefinitionOf(this), 0x29);
        CatalogResource *resource = CatalogResource::CreateInstance();
        resource->Load(this, id, WordOf(DefinitionOf(this), 9) == 2);
        mCachedCatalogResource = resource;
    }
    return mCachedCatalogResource;
}

// Wii's name. The picture gets a shader of its own, known by the type's GUID.
void ObjSelector::SetThumbnail(ETexture *texture)
{
    if (mThumbnail && ((ERShader *)mThumbnail)->GetShader()
        && ((ERShader *)mThumbnail)->GetShader()->GetTexture(0) == texture)
        return;
    if (!mThumbnail)
        mThumbnail = new ERShader;
    ((ERShader *)mThumbnail)->CreateEShaderForTexture(texture);
    ObjectDataObjDefinition &definition = DefinitionOf(this);
    mThumbnail->field_0x10_a = 0x74;
    mThumbnail->field_0x8 = GuidOf(definition);
    ((ERShader *)mThumbnail)->mTextures[0]->field_0x8 = GuidOf(definition);
    ((ERShader *)mThumbnail)->mTextures[0]->field_0x10_a = GuidOf(definition);
    _shaderman.AddResource(mThumbnail, GuidOf(definition));
}

// A size the compiler can't see where memcpy is written: it calls memcpy instead of copying the
// words itself.
static inline void CopyDef(void *to, const void *from, u32 size)
{
    memcpy(to, from, size);
}

// Wii's name. A copy of the shader's picture, when that is 32 by 32 with 8 bits a pixel and a
// palette of 32.
void ObjSelector::SetThumbnail(ERShader *shader)
{
    if (shader == 0)
        return;
    ERTexture *source = shader->mTextures[0];
    if (source == 0 || source->mTexture == 0)
        return;
    ETextureDef def;
    CopyDef(&def, &source->mTexture->mDef, sizeof(def));
    def.mName = "CopiedThumbnail";
    if (def.mWidth == 0x20 && def.mHeight == 0x20 && def.mBitsPerPixel == 8 && def.field_0x1b == 0x20) {
        ETexture *copy = _pGfx->CreateTexture(def);
        if (copy) {
            if (TextureUtils::CopyTexture8To8(source->mTexture, copy))
                SetThumbnail(copy);
            else
                _pGfx->Destroy(copy);
        }
    }
}
