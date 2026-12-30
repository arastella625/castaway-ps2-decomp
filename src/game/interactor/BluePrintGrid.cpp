// The game calls CTilePt's out-of-line copies here.
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/Interactor.h"
#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/graphics/EGEVert.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/resource/ERTexture.h"
#include "engine/graphics/ETexture.h"
#include "engine/graphics/ETextureDef.h"
#include "engine/manager/EShaderManager.h"
#include "engine/utility/TextureUtils.h"
#include "game/EHouse.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/InteractorVisualizerInline.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"

extern "C" f32 ceilf(f32 x);

// The body of ERShader's operator new (0x44FE60), which the array's constructor loop inlines.
inline void *ERShader::operator new(unsigned int size)
{
    return _shaderman.Alloc(size, 8);
}

inline InteractorModule::GridSegment::GridSegment()
{
    mShader = new ERShader;
}

inline InteractorModule::GridSegment::~GridSegment()
{
    if (mShader) {
        _shaderman.DelRef(mShader, 0);
        mShader = 0;
    }
}

// Divides the lot into segments of up to 64 by 64 tiles and makes a shader for each.
InteractorModule::BluePrintGrid::BluePrintGrid()
{
    cFixedWorld *world = GetFixedWorld();
    mYSize = world->GetYSize() - 1;
    mXSize = world->GetXSize() - 1;
    mColumns = (int)ceilf(mYSize * (1.0f / 64.0f));
    mRows = (int)ceilf(mXSize * (1.0f / 64.0f));
    mSegmentCount = mColumns * mRows;
    mSegments = new GridSegment[mSegmentCount];
    for (int row = 0; row < mRows; row++) {
        for (int column = 0; column < mColumns; column++) {
            char name[32];
            int index = row * mColumns + column;
            GridSegment *segment = &mSegments[index];
            Sprintf(name, "*blueprintgrid_%d*", index);
            InitializeShader(segment->GetERShader(), name);
            segment->mFirstY = column * 64 + 1;
            segment->mLastY = column * 64 + 64 < mYSize ? column * 64 + 64 : mYSize;
            segment->mFirstX = row * 64 + 1;
            segment->mLastX = row * 64 + 64 < mXSize ? row * 64 + 64 : mXSize;
        }
    }
    m_bGridModeHasChanged = 1;
    BuildTextures();
}

InteractorModule::BluePrintGrid::~BluePrintGrid()
{
    if (mSegments) {
        delete[] mSegments;
        mSegments = 0;
    }
    mSegmentCount = 0;
    mColumns = 0;
    mRows = 0;
}

// Fills the palette, then gives the shader a new 64 by 64 texture under the name's ID.
// BUG: the texture's size is set to the ID too.
void InteractorModule::BluePrintGrid::InitializeShader(ERShader *shader, char *name)
{
    for (int i = 0; i < 7; i++) {
        u8 color[4];
        color[0] = m_Colors[i][0];
        color[1] = m_Colors[i][1];
        color[2] = m_Colors[i][2];
        color[3] = (u8)(m_Colors[i][3] * (TextureUtils::s_fullAlphaValue * (1.0f / 255.0f)));
        TextureUtils::ArrayToColor32(color, &m_Palette[i]);
    }
    ETextureDef def;
    def.mName = name;
    def.mHeight = 0x40;
    def.mWidth = 0x40;
    def.mBitsPerPixel = 0x20;
    def.field_0x18 = 1;
    ETexture *texture = _pGfx->CreateTexture(def);
    u32 id = EResourceManager::CalcId(name, true);
    shader->CreateEShaderForTexture(texture);
    shader->field_0x10_a = 0x74;
    shader->field_0x8 = id;
    shader->mTextures[0]->field_0x8 = id;
    shader->mTextures[0]->field_0x10_a = id;
    shader->GetShader()->ClearZTest();
    _shaderman.AddResource(shader, id);
}

// Wii: IsPlaceable, neither flag 0x20 nor 0x80.
static inline int IsPlaceable(const cFixedWorld *world, const CTilePt &tile)
{
    u8 flags = world->GetFlags(tile);
    return !(flags & 0x20) && !(flags & 0x80);
}

// Colours the tiles where the object in hand can't stand. A multi-tile object, or one whose
// definition has type 0x10, needs a tile that can be built on.
void InteractorModule::BluePrintGrid::BuildTextures()
{
    if (!m_pObjectInHand || !m_bGridModeHasChanged)
        return;
    cFixedWorld *world = GetFixedWorld();
    cXObject *object = m_pObjectInHand;
    bool build = object->IsMultiTile();
    m_bGridModeHasChanged = 0;
    if (!build && m_pObjectInHand->GetSelector()) {
        s16 *definition = m_pObjectInHand->GetSelector()->GetDefinition();
        if (definition)
            build = definition[9] == 0x10;
    }
    int x; // declared out here, which orders the two counters' stack slots
    for (int i = 0; i < mSegmentCount; i++) {
        GridSegment *segment = &mSegments[i];
        ETexture *texture = segment->GetERShader()->GetShader()->GetTexture(0);
        bool swizzled = TextureUtils::PrepareTextureForUpdateBegin(texture);
        texture->UpdateBegin(0);
        int a;
        int b;
        u32 *pixels = (u32 *)texture->UpdateMipLevel(0, a, b);
        int width = texture->mDef.mWidth;
        for (x = segment->mFirstX; x <= segment->mLastX; x++) {
            for (int y = segment->mFirstY; y <= segment->mLastY; y++) {
                CTilePt tile(x, y, 0);
                int color = 1;
                if (build) {
                    if (world->IsBuildable(tile))
                        color = 0;
                } else {
                    if (IsPlaceable(world, tile))
                        color = 0;
                }
                pixels[(x - 1) * width + (y - 1)] = m_Palette[color];
            }
        }
        texture->UpdateEnd();
        TextureUtils::PostUpdateEnd(texture, swizzled);
    }
}

// One quad a segment, a little above the ground.
void InteractorModule::BluePrintGrid::Draw(ERC *rc)
{
    if (!m_pObjectInHand)
        return;
    BuildTextures();
    for (int i = 0; i < mSegmentCount; i++) {
        GridSegment *segment = &mSegments[i];
        f32 y0 = segment->mFirstY;
        f32 y1 = segment->mLastY;
        f32 x0 = segment->mFirstX;
        f32 x1 = segment->mLastX;
        f32 height = InteractorVisualizer::s_gridDrawOffset[_globals.mHouse->GetLotNum() - 1];
        f32 u = (y1 - y0 + 1.0f) * (1.0f / 64.0f);
        f32 v = (x1 - x0 + 1.0f) * (1.0f / 64.0f);
        segment->GetERShader()->Select(rc, 0);
        EGEVert verts[4];
        verts[0].mColor[0] = 0xff;
        verts[0].mColor[1] = 0xff;
        verts[0].mColor[2] = 0xff;
        verts[0].mColor[3] = 0x80;
        verts[0].mNormal[0] = 0;
        verts[0].mNormal[1] = 0;
        verts[0].mNormal[2] = 0x7f;
        verts[0].mNormal[3] = 0x80;
        SetUV(verts[0].mUVs, EVec2(u, 0.0f));
        SetVec4(verts[0].mPosition, y1 + 1.0f, x0, height, 1.0f);
        verts[1] = verts[0];
        SetUV(verts[1].mUVs, EVec2(0.0f, 0.0f));
        SetVec4(verts[1].mPosition, y0, x0, height, 1.0f);
        verts[2] = verts[0];
        SetUV(verts[2].mUVs, EVec2(u, v));
        SetVec4(verts[2].mPosition, y1 + 1.0f, x1 + 1.0f, height, 1.0f);
        verts[3] = verts[0];
        SetUV(verts[3].mUVs, EVec2(0.0f, v));
        SetVec4(verts[3].mPosition, y0, x1 + 1.0f, height, 1.0f);
        rc->TriStrip(verts, 4);
    }
}
