// SimTexturePart: making one of a Sim's four skin maps, and drawing the skin into it.

#include "game/cas/SimModelTSC6.h"

#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ETexture.h"
#include "engine/graphics/ETextureDef.h"
#include "engine/manager/ETextureManager.h"
#include "engine/resource/ERTexture.h"
#include "engine/resource/EResourceAlloc.h"
#include "engine/utility/TextureUtils.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/CasUtils.h"
#include "game/cas/SkinCompositor.h"

// Wii: ETexture's, inlined on PS2.
static inline u32 GetXSize(const ETexture *texture)
{
    return texture->mDef.mWidth;
}

static inline u32 GetYSize(const ETexture *texture)
{
    return texture->mDef.mHeight;
}

// SkinCompositor.cpp has these three as functions.
inline SkinCompositor::SkinCompositor()
    : mTexture(0), mPixels(0), mBuffer(0), mTarget(0), field_0x10(0), mSize(0x100), mLocation(0),
      mPalettized(0), mForGame(0)
{
    Reset(0);
}

inline SkinCompositor::~SkinCompositor()
{
    Reset(0);
}

inline void SkinCompositor::CreateSkinQuadrantHiRes(ERTexture *target, u8 location, CasSimDescription &description)
{
    CreateSkin(target, location, description, false);
}

inline bool SkinCompositor::CreateSkinQuadrantPrecomposited(ERTexture *target, u32 id, bool highRes)
{
    if (!target || !target->mTexture || !id)
        return false;
    if (id == target->GetResId())
        return true;
    ERTexture *source = (ERTexture *)_textureman.AddRef(id, 0, 0);
    if (!source || !source->mTexture)
        return false;
    ETextureDef def;
    SimTexturePart::GetSkinTextureDef(def, highRes);
    if (GetXSize(source->mTexture) != def.mWidth || GetYSize(source->mTexture) != def.mHeight) {
        source->DelRef();
        return false;
    }
    bool loaded = TextureUtils::LoadTexture(id, target->mTexture, 0);
    source->DelRef();
    return loaded;
}

// A Sim of the game's own has its maps ready on the disc; any other has them composited.
void SimTexturePart::Composite()
{
    SkinCompositor compositor;
    if (mModel->GetSimDescriptionRef().GetFlag(1)) {
        if (compositor.CreateSkinQuadrantPrecomposited(
                mTexture, CasUtils::GetGameStateTextureID(field_0x10.c_str(), !mHighRes), mHighRes))
            return;
    }
    if (mHighRes)
        compositor.CreateSkinQuadrantHiRes(mTexture, mLocation, mModel->GetSimDescriptionRef());
    else
        compositor.CreateSkinQuadrantLoRes(mTexture, mLocation, mModel->GetSimDescriptionRef());
}

// Makes the map's texture under the name the Sim's description gives it. When a texture has the
// name already, a number is put behind the name, 2 to 99; when all are taken, unused textures are
// freed once and the numbers tried again.
void SimTexturePart::Create(const char *name, bool highRes)
{
    Deallocate();
    ETextureDef def;
    GetSkinTextureDefInline(def, highRes);
    mHighRes = highRes;
    field_0xc = name;
    CasSimDescription &description = mModel->GetSimDescriptionRef();
    u32 id = description.GetCompositeTextureID(name, (Sim::eSimPartsMapLocation)mLocation);
    field_0x10 = description.GetCompositeTextureName(name, (Sim::eSimPartsMapLocation)mLocation);
    if (_textureman.IsLoaded(id)) {
        EString numbered(name);
        u32 number = 2;
        u32 round = 0;
        do {
            if (number >= 100) {
                if (round >= 1) {
                    round++;
                    break;
                }
                _textureman.FreeUnreferencedResources();
                round++;
                number = 2;
            }
            numbered.Format("%s%i", name, number);
            number++;
            id = description.GetCompositeTextureID(numbered.c_str(), (Sim::eSimPartsMapLocation)mLocation);
        } while (_textureman.IsLoaded(id));
        if (round > 1)
            return;
        field_0x10 = description.GetCompositeTextureName(numbered.c_str(), (Sim::eSimPartsMapLocation)mLocation);
    }
    def.mName = field_0x10.c_str();
    ETexture *texture = _pGfx->CreateTexture(def);
    if (texture) {
        mTexture = new ERTexture;
        if (!mTexture) {
            do {
                if (texture) {
                    bool flush = _pGfx->NeedFlushToDestroy(texture);
                    _pGfx->Destroy(texture);
                    if (flush)
                        _pGfx->Flush();
                    texture = 0;
                }
            } while (0);
        } else {
            mTexture->Attach(texture);
            mTexture->field_0x10_a = def.mWidth * def.mHeight * (def.mBitsPerPixel >> 3)
                + def.field_0x14 * (def.field_0x1b >> 3);
            _textureman.AddResource(mTexture, id);
        }
    }
}
