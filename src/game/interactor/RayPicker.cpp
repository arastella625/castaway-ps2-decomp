#define RAYPICKER_INLINE
#include "game/interactor/RayPicker.h"
#include "common/EGlobal.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ELights.h"
#include "engine/graphics/EMaterial.h"
#include "engine/graphics/ERShader.h"
#include "engine/graphics/ERenderSurface.h"
#include "engine/graphics/ETexture.h"
#include "engine/resource/ERModel.h"
#include "engine/utility/TextureUtils.h"
#include "game/EHouse.h"
#include "game/EIWallPart.h"
#include "game/ISimsObjectModel.h"
#include "game/cas/ReleaseMacros.h"
#include "game/cas/SimRenderer.h"
#include "game/interactor/CameraManager.h"
#include "game/level/ERLevel.h"
#include "game/simulator/core2/cXPerson.h"

// Wii's name: a wall that the walls-down view hides.
static inline bool IsDown(EInstance *wall)
{
    return ((EIWallPart *)wall)->mWallType[0] == 0x15;
}

// `widen` makes the boxes of the walls one tile long a tile longer at each end.
EInstance *RayPicker::FindClosestArchitectureHit(ESimsCam *camera, u32 x, u32 y, f32 &distance,
                                          eastl::vector<EInstance *, eastl::allocator> &hits, bool widen)
{
    EVec2 screen((f32)x / mScreenWidth, (f32)y / mScreenHeight);
    EVec3 direction;
    _globals.TransformToWorld(screen, direction);
    E3DWindow *window = _globals.GetWin();
    if (!window)
        return 0;
    EVec3 eye(window->mPosition);
    ERLevel *level = _globals.mHouse->mLevel;
    int count = level->mNumInstances;
    EInstance *closest = 0;
    f32 best = 3.4028235e38f;
    for (int i = 0; i < count; i++) {
        EInstance *wall = level->mInstances[i];
        if (!wall->mIsWall || wall->mIsShadow)
            continue;
        EBound3 bounds(*wall->GetBounds());
        f32 at = 3.4028235e38f;
        EVec3 point;
        EVec3 max(bounds.mMax);
        EVec3 min(bounds.mMin);
        if (mMultisampling && widen) {
            f32 width = max.x - min.x;
            f32 depth = max.y - min.y;
            if (width == 1.0f) {
                max.x += 1.0f;
                min.x -= 1.0f;
            } else if (depth == 1.0f) {
                max.y += 1.0f;
                min.y -= 1.0f;
            }
        }
        EBound3 box(min, max);
        bool hit = IntersectRayAABB(eye, direction, box, at, point);
        f32 zero = 0.0f;
        f32 nearPlane = camera->GetNearPlane();
        if (mMultisampling && hit && at != zero && at > nearPlane && !wall->IsHidden() && !IsDown(wall))
            hits.push_back(wall);
        if (hit && at < best && at != 0.0f && at > nearPlane && !wall->IsHidden() && !IsDown(wall)) {
            closest = wall;
            best = at;
            distance = best;
        }
    }
    return closest;
}

EInstance *RayPicker::FindClosestBasedOnBBox(const eastl::vector<EInstance *, eastl::allocator> &instances,
                                      ESimsCam *camera, u32 x, u32 y, f32 &distance, EVec3 &hit)
{
    EVec2 screen((f32)x / mScreenWidth, (f32)y / mScreenHeight);
    EVec3 direction;
    _globals.TransformToWorld(screen, direction);
    E3DWindow *window = _globals.GetWin();
    if (!window)
        return 0;
    EVec3 eye(window->mPosition);
    int count = instances.size();
    EInstance *closest = 0;
    f32 best = 3.4028235e38f;
    for (int i = 0; i < count; i++) {
        EInstance *instance = instances[i];
        EBound3 bounds(*instance->GetBounds());
        f32 at = 3.4028235e38f;
        bool met = IntersectRayAABB(eye, direction, bounds, at, hit);
        f32 zero = 0.0f;
        f32 nearPlane = camera->GetNearPlane();
        if (met && at < best && at != zero && at > nearPlane) {
            best = at;
            closest = instance;
            distance = best;
        }
    }
    return closest;
}

// The small surface the picture is drawn into; the caller destroys it.
void RayPicker::InitWindow(E3DWindow &window, ERC *erc)
{
    ERenderSurfaceDef def;
    def.mClearColor = EVec3(0.0f);
    def.mWidth = mWidth;
    def.mHeight = mHeight;
    def.field_0x18 = mDepth != 0x10;
    def.field_0x1c = 0;
    _pGfx->Flush();
    _pGfx->DiscardAllVram();
    ERenderSurface *surface = _pGfx->CreateRenderSurface(def);
    window.SetRenderSurface(surface, 5);
    window.Select(erc);
}

// TextureUtils::ColorToArray32 with a local for each channel, as CharacterImageMaker's loops have it.
static inline void UnpackDrawnColor(u32 color, u8 *array)
{
    u32 red = color & 0xff;
    u32 green = (color & 0xff00) >> 8;
    u32 blue = (color & 0xff0000) >> 16;
    u32 alpha = (color & 0xff000000) >> 24;
    array[0] = red;
    array[1] = green;
    array[2] = blue;
    array[3] = alpha;
}

inline void RayPicker::GetColorFromFrameBuffer(ETexture *texture, int x, int y, u8 *color)
{
    u8 pixel[4] = {0, 0, 0, 0};
    int width = 0;
    int height = 0;
    u32 *pixels = (u32 *)texture->UpdateMipLevel(0, width, height);
    UnpackDrawnColor(pixels[width / 4 * y + x], pixel);
    color[0] = pixel[0];
    color[1] = pixel[1];
    color[2] = pixel[2];
    color[3] = pixel[3];
}

// Wii: ERC::ModelMatrix, not a function on PS2.
static inline void OneModelMatrix(ERC *erc, const EMat4 *matrix)
{
    erc->ModelMatrices(matrix, 1);
}

eastl::vector<ISimInstance *, eastl::allocator> &RayPicker::CreateImageMultiSampled(
    const eastl::vector<ISimInstance *, eastl::allocator> &instances, int x, int y,
    const eastl::vector<EInstance *, eastl::allocator> &walls,
    eastl::vector<ISimInstance *, eastl::allocator> &hits, bool &nothing, bool &b)
{
    E3DWindow *window = _globals.GetWin();
    if (!window)
        return hits;
    ERC *erc = _pGfx->Open((RCMode)0);
    window->Select(erc);
    InitWindow(*window, erc);
    EShader::m_gLastShaderSet = 0; // Wii: EShader::DirtyShader
    _globals.mDefaultShader->Select(erc, 0);
    EMaterial material;
    erc->Material(&material);
    EVec4 black(0.0f, 0.0f, 0.0f, 1.0f);
    erc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), black,
              0.0f);

    int count = instances.size();
    erc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    erc->ZTest(true, 3, 0, 0);
    ELights lights;
    erc->EnableGeometryModes(8);
    erc->Lights(&lights);
    erc->DisableRasterModes(0x40, 0);
    erc->DisableRasterModes(0x10, 0);
    erc->DisableRasterModes(0x80, 0);
    erc->Stencil(0, 0, 1);
    u16 ids[63];
    int i;
    int step = 1; // 8 on the Wii, which adds 2 as well
    for (i = 0; i < 63; i++)
        ids[i] = (u16)(i + 1) * step;

    for (i = 0; i < count; i++) {
        ISimInstance *instance = instances[i];
        bool person = false;
        ERModel *model = instance->mData.mModel;
        if (instance->mObject->IsPerson())
            person = instance->mObject->GetPerson()->GetServiceNPC() == 0;
        if (!model && !person)
            continue;
        EAnimController *controller = &instance->mAnimController;
        bool animated = ((ISimsObjectModel *)instance)->mAnimMode != 0;
        int nodes = 0;
        EMat4 *matrices = 0;
        if (controller) {
            nodes = controller->GetNodeCount();
            matrices = controller->GetNodeMatrices();
        }
        if (!person) {
            if (model->field_0x9c && model) {
                erc->ModelMatrixList(matrices, nodes);
            } else if (controller && nodes > 0 && matrices && animated) {
                erc->ModelMatrices(matrices, nodes);
            } else {
                EMat4 matrix;
                if (controller && matrices && animated)
                    matrix = *matrices;
                else
                    matrix = instance->mAnimMatrix;
                matrix.m[3][2] += ((ISimsObjectModel *)instance)->GetHeightOffset();
                OneModelMatrix(erc, &matrix);
            }
        }
        lights.mAmbient = EVec3(0.0f, ids[eastl::min(i, 63)] / 128.0f + 0.0078125f, 0.0f);
        erc->EnableGeometryModes(8);
        erc->Lights(&lights);
        if (person)
            SimRenderer::RenderNoShader(erc, ((ESim *)instance)->mSimModel, *controller, 0, matrices, nodes,
                                        false);
        else if (model)
            model->DrawGeometry(erc);
    }
    _pGfx->Flush();
    ETextureDef def;
    def.mName = "*Picker_Image*";
    def.mWidth = 128;
    def.mHeight = 64;
    def.mBitsPerPixel = 0x20;
    def.field_0x18 = 1;
    def.field_0x19 = 0;
    def.field_0x14 = 0;
    ETexture *image = _pGfx->CreateTexture(def);
    ERenderSurface *surface = window->mSurface;
    surface->CopyToTexture(image);
    if (!image)
        return hits;
    bool swizzled = TextureUtils::PrepareTextureForUpdateBegin(image);
    image->UpdateBegin(1);
    int left = 0;
    int right = 0;
    int top = 0;
    int bottom = 0;
    f32 across = (f32)x / mScreenWidth;
    f32 down =
        (f32)y / mScreenHeight;
    int px = (int)((f32)mWidth * across);
    int py = (int)((f32)mHeight * down);
    left = px - mRadius;
    left = eastl::max(0, left);
    right = px + mRadius;
    right = eastl::min(right, mWidth - 1);
    top = py - mRadius;
    top = eastl::max(0, top);
    bottom = py + mRadius;
    bottom = eastl::min(bottom, mHeight - 1);
    // Declared here: known to be 0 any earlier, it would serve as max's 0 as well and take the
    // register that holds `this`.
    int empty = 0;
    for (int column = left; column <= right; column++) {
        for (int row = top; row <= bottom; row++) {
            u8 color[4];
            GetColorFromFrameBuffer(image, column, row, color);
            int green = color[1];
            if (green) {
                int found = -1;
                for (int id = 0; id <= count; id++) {
                    if (ids[eastl::min(id, 63)] == green) {
                        found = id;
                        break;
                    }
                }
                if (found != -1 && found < count) {
                    if (eastl::find(hits.begin(), hits.end(), instances[found]) == hits.end())
                        hits.push_back(instances[found]);
                }
            } else {
                empty++;
            }
        }
    }
    if ((f32)empty > (right - left + 1) * (bottom - top + 1) * 0.5f)
        nothing = true;
    image->UpdateEnd();
    TextureUtils::PostUpdateEnd(image, swizzled);
    DESTROY_GFX(image);
    erc->RenderSurface(0, 5);
    window->SetRenderSurface(0, 5);
    window->Select(erc);
    _pGfx->Destroy(surface);
    _pGfx->Close(erc);
    return hits;
}
