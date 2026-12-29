#include "game/simulator/core/ObjSelector.h"

#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETexture.h"
#include "engine/resource/EResourceAlloc.h"
#include "engine/utility/TextureUtils.h"
#include "game/simulator/core/CatalogResourceImpl.h"
#include "game/simulator/objectdata/ObjectDataObjDefinition.h"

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
        if (WordOf(mObjDefinition, 9) == 1 && CountTypeAttributes() && GetTypeAttributes()[0] >= 2000
            && GetTypeAttributes()[0] <= 2063)
            id = GetTypeAttributes()[0];
        if (id == 0)
            id = WordOf(mObjDefinition, 0x29);
        CatalogResource *resource = CatalogResource::CreateInstance();
        resource->Load(this, id, WordOf(mObjDefinition, 9) == 2);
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
    ObjectDataObjDefinition &definition = mObjDefinition;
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

#ifdef NON_MATCHING
#include "common/EGlobal.h"
#include "engine/graphics/ERShader.h"
#include "engine/graphics/ETexture.h"
#include "engine/manager/EShaderManager.h"
#include "game/animation/SAnimator2.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/NghResFile.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/ReconObject.h"
#include "game/simulator/core2/ThumbnailLoader.h"

// 0x19E6C0, 3 of 148 words missing and the rest in line: the game keeps a copy of the texture in
// a0, a load of its field 0x14 and the 0x100 it was compared with, though the branch is gone.
// Tried: nested tests, one test with &&, a switch, a bool result, dead loads in the body, a
// reference or pointer to the ETextureDef. Clearing the pointer in the body (texture = 0) brings
// back the load and the 0x100 but not the copy.
// Wii: GetNpcShaderId. The picture of a character that came with the game; 0 for one made in
// Create-a-Sim.
static inline u32 GetNpcShaderId(int guid, CasSimDescription *description)
{
    if (description->field_0x80 != -1)
        return 0;
    const RelationshipTable *row = _globals.GetRelationshipTableRow(guid);
    if (row)
        return row->mShaderId;
    return 0;
}

// Wii's name. The picture of a character: a service Sim's, one that came with the game, the one
// in the save, or one drawn now. The caller gets a reference; 0 when there is none.
bool ObjSelector::GetThumbnail(ERShader **shader)
{
    if (!mThumbnail && mServiceNPC) {
        if (mServiceNPC->mShaderId)
            mThumbnail = _shaderman.AddRef(mServiceNPC->mShaderId, 0, 0);
    } else if (!mThumbnail) {
        CasSimDescription *description = mSimDescription;
        if (description) {
            u32 id = GetNpcShaderId(GuidOf(mObjDefinition), description);
            if (id) {
                mThumbnail = _shaderman.AddRef(id, 0, 0);
                if (mThumbnail && ((ERShader *)mThumbnail)->GetShader() &&
                    ((ERShader *)mThumbnail)->GetShader()->GetTexture(0)) {
                    ETexture *texture = ((ERShader *)mThumbnail)->GetShader()->GetTexture(0);
                    // Nothing is left of what this guarded.
                    if (texture->mDef.field_0x14 == 0x100 && texture->mDef.mWidth == 0x20 &&
                        texture->mDef.mHeight == 0x20) {
                    }
                }
            } else {
                u16 resource = Globs::pNghResFile->GetResIDFromThumbGUID(GuidOf(mObjDefinition));
                Memory::HandleNode *node = 0;
                if (resource)
                    node = Globs::pNghResFile->GetByID(0x74686d62, (s16)resource, 0);
                if (node) {
                    ThumbnailLoader loader(this);
                    ReconLoadObject(&loader, node, 0x74686d62, 0);
                } else {
                    bool empty = true;
                    if (mSimulatorPerson) {
                        ESim *sim = (ESim *)mSimulatorPerson->mESimPerson;
                        if (sim && sim->mModelLoaded) {
                            sim->CreateThumbnail();
                            empty = false;
                        }
                    }
                    if (empty)
                        SetThumbnail(ThumbnailLoader::CreateEmptyThumbnail());
                    mThumbnail->field_0x8 = GuidOf(mObjDefinition);
                }
            }
        }
    }
    if ((*shader = (ERShader *)mThumbnail) != 0) {
        mThumbnail->AddRef();
        return true;
    } else {
        return false;
    }
}
#endif
