#include "common/EGlobal.h"
#include "common/EVec3Length.h"
#include "common/EVec4.h"
#include "engine/effects/EffectsManager.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERenderSurface.h"
#include "engine/utility/Fade.h"
#include "game/EIFloor.h"
#include "game/GameEffectsManager.h"
#include "game/ISimInstance.h"
#include "game/ScreenshotWriter.h"
#include "game/animation/WindTree.h"
#include "game/interactor/CameraManager.h"
#include "game/level/EIStaticModel.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/ELightGrid.h"
#include "game/level/EMidLotInstance.h"
#include "game/level/EOrderTableData.h"
#include "game/level/ERLevel.h"
#include "game/level/SequenceManager.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/cXPerson.h"
#include "weather/WeatherManager.h"

extern f32 _gamedt; // 0x49FDC8

// Wii's names.
extern f32 s_outsidePointLightDimmer;  // 0x50C0AC
extern EVec3 s_outsideAmbient;         // 0x50BA08
extern EVec3 s_outsideDiffuse;         // 0x50BA18
extern f32 indoorObjectCullDistanceSq; // 0x50B9E4
extern ERC *g_pRC;                     // 0x49213C
// Raster modes that every shader gets besides its own (0x437B30). Name ours.
extern u16 g_extraRasterModes;         // 0x4A3FA6

void EvaluateFloorLights(const ELightGrid &grid, int room, EVec3 &ambient, EVec3 &directional); // 0x34B8A8

// Wii: IsWindow and IsHutObject, cXObject's; its own are in cXObject.cpp.
static inline bool IsWindow(cXObject *object)
{
    bool window = false;
    if (object->GetTypeOutOfLine() == 8 && (s16)object->mSelector->GetFnTable()->HasFunction(kObjEntryPortal) == 0)
        window = true;
    return window;
}

static inline bool IsHutObject(cXObject *object) { return object->GetTypeOutOfLine() == 0x11; }

// Wii: EMat4's operator*=. It returns the matrix by value, so the caller has a spare copy.
static inline EMat4 MultiplyBy(EMat4 &mat, const EMat4 &by)
{
    EMat4 product;
    product.Mult4x4(mat, by);
    CopyMat4(&mat, product);
    return mat;
}

// Wii: Setup__14ELevelDrawDataFP3ERCP9E3DWindowRC5EVec3; inlined on PS2. The matrix flattens what
// it draws along the light's direction.
static inline void SetupDrawData(ELevelDrawData &data, ERC *rc, E3DWindow *window, const EVec3 &direction)
{
    data.mRC = rc;
    data.mWindow = window;
    data.mLookPos = window->mPosition;
    data.mCameraRow[3] = window->mCamera[3];
    data.mShadowDir = direction;
    data.mShadowDir.z -= 0.4f;
    Normalize(data.mShadowDir);
    f32 z = -1.0f / data.mShadowDir.z;
    data.mViewMatrix.Id();
    data.mViewMatrix.m[2][0] = data.mShadowDir.x / z;
    data.mViewMatrix.m[2][1] = data.mShadowDir.y / z;
    data.mViewMatrix.m[2][2] = 0.0f;
    MultiplyBy(data.mViewMatrix, window->mLookAt);
    data.mShader = 0;
    data.mModelMatrix = 0;
    data.mSentViewMatrix = 0;
    data.mAnimController = 0;
    data.mLights = 0;
}

static inline ELevelDrawData &DrawData(ERLevel *level) { return *(ELevelDrawData *)level->mDrawData; }

// The frame: the lights, what is in sight and how far it is faded, the sky, the outer lot, the roofs,
// the lot, the trees and wall posts, the shadows, the floors' stencil, the effects, and last the order
// table with what has to be sorted.
void ERLevel::Draw(ERC *erc)
{
    GetLightGrid()->Update(*(TNodeList<EILight *> *)&mLights, mInstances, mNumInstances, mNumRooms);
    UpdatePerRoomData();
    field_0x2b614 = 0;
    Room *outside = gRoomManager->GetRoom(0);
    if (outside)
        s_outsidePointLightDimmer = outside->field_0x50;
    EvaluateFloorLights(*GetLightGrid(), 0, s_outsideAmbient, s_outsideDiffuse);

    E3DWindow *window = (E3DWindow *)EWindow::m_pCurrent3DWindow;
    g_pRC = erc;
    int strongest = GetLightGrid()->GetRoomData(0).GetStrongestDirectionalLightIndexInline();
    if (strongest >= 0) {
        const EVec3 &direction = GetLightGrid()->GetRoomData(0).mDirectional[strongest].mPos;
        SetupDrawData(DrawData(this), erc, window, direction);
    } else
        SetupDrawData(DrawData(this), erc, window, EVec3(0.0f, 0.0f, 1.0f));

    f32 range = mSortMax - mSortMin;
    mSortFar = mSortMax;
    if (range <= 0.0f)
        range = 0.01f;
    mSortScale = 46.0f / range;
    mSortMin = 9999999.0f;
    mSortMax = -9999999.0f;
    m_fillingOrderTable = true;
    m_raycastDelayed = m_raycastThrottled;
    m_raycastThisFrame = 0;
    m_raycastThrottled = 0;
    GetWeatherManager()->Draw(erc);

    const EVec3 &eye = window->mPosition;
    EVec3 look(window->mDirection);
    for (int i = 0; i < mNumRooms; i++) {
        EIFloor *floor = (EIFloor *)mFloors[i];
        if (!floor)
            continue;
        if (i == 0) {
            if (_globals.mEnableUnevenTerrain)
                floor->mOutOfSight = true;
            else
                floor->mOutOfSight = false;
            floor->mOcclusionHeight = -100.0f;
        } else if (floor->VisibilityTest(*mWindow) == 1) {
            floor->mOutOfSight = true;
        } else {
            floor->mOutOfSight = false;
            EBound3 bounds(*floor->GetBounds());
            EVec3 low;
            EVec3 high;
            low = bounds.mMin - eye;
            high = bounds.mMax - eye;
            f32 x = CallFabsf(low.x) < CallFabsf(high.x) ? low.x : high.x;
            f32 y = CallFabsf(low.y) < CallFabsf(high.y) ? low.y : high.y;
            if (x * x + y * y < indoorObjectCullDistanceSq) {
                floor->mOcclusionHeight = -100.0f;
            } else {
                f32 nearSide;
                f32 farSide;
                if (CallFabsf(look.x) > CallFabsf(look.y)) {
                    if (CallFabsf(low.x) < CallFabsf(high.x)) {
                        nearSide = low.x;
                        farSide = high.x;
                    } else {
                        nearSide = high.x;
                        farSide = low.x;
                    }
                } else {
                    if (CallFabsf(low.y) < CallFabsf(high.y)) {
                        nearSide = low.y;
                        farSide = high.y;
                    } else {
                        nearSide = high.y;
                        farSide = low.y;
                    }
                }
                floor->mOcclusionHeight = farSide / nearSide * (3.0f - eye.z) + eye.z;
            }
        }
    }

    int i;
    mNumDrawnInstances = 0;
    for (i = mNumOuterLotInstances; i < mNumInstances; i++) {
        EInstance *instance = mInstances[i];
        ISimInstance *sim = 0;
        if (instance->mInstanceFlags & 0x400000)
            sim = (ISimInstance *)instance;
        if (sim) {
            cXObject *object = sim->mObject;
            if (object) {
                if (object->IsRoof()) {
                    if (_globals.mHutTransparency != 0)
                        continue;
                } else if (object->IsStructure() || IsWindow(object) || IsHutObject(object)) {
                    if (_globals.mHutTransparency == 2)
                        continue;
                }
            }
        }
        instance->field_0x4 = instance->field_0x10 ? instance->VisibilityTest(*mWindow) : 0;
        if (!instance->field_0x10 || !(instance->field_0x4 & 1)) {
            if (ObjectShouldBeOccluded(instance))
                continue;
            mDrawnInstances[mNumDrawnInstances] = instance;
            mNumDrawnInstances++;
            if (!instance->mFrontPlaneFade)
                continue;
            EBound3 bounds(*instance->GetBounds());
            if (sim && !sim->GetIsPerson()) {
                f32 z = sim->mAnimMatrix.m[3][2];
                bounds.mMin.z += z;
                bounds.mMax.z += z;
            }
            if (bounds.mMax.z < 1.0f)
                instance->field_0x4 &= 0xFFFFFFF9;
            f32 time = instance->mFrontPlaneFade == 1 ? _dt : 10.0f;
            f32 lowest = 0.0f;
            if (instance->field_0x4 == 0 && instance->mInterestFade == 1
                && bounds.mMax.z > g_pyramidFade.GetExcludeFromFadeHeight()
                && !g_pyramidFade.IsOutsideFadeVolume(instance, bounds)) {
                instance->field_0x4 |= 2;
                lowest = g_pyramidFade.GetAlphaMin();
                if (g_pyramidFade.GetInstantFade() == 1)
                    time = 1.0e8f;
            }
            if (instance->field_0x4 & 4) {
                instance->SetInstAlpha(instance->GetInstAlpha() - 4.0f * time);
            } else if (instance->field_0x4 & 2) {
                f32 alpha = instance->GetInstAlpha() - 2.0f * time;
                if (alpha < lowest)
                    alpha = lowest;
                instance->SetInstAlpha(alpha);
            } else if (instance->GetInstAlpha() < 1.0f) {
                instance->SetInstAlpha(instance->GetInstAlpha() + 3.0f * time);
            }
        }
    }

    for (i = 0; i < field_0x2ad14; i++)
        mInstances[i]->DoLightingCalculation();
    for (i = 0; i < mNumDrawnInstances; i++)
        mDrawnInstances[i]->DoLightingCalculation();
    erc->Stencil(0, 0, 0);
    if (field_0x2ad14 > 0) {
        for (i = 0; i < field_0x2ad14; i++)
            mInstances[i]->Draw(DrawData(this));
        DrawOrderTable();
    }

    int first = field_0x2ad14 + field_0x2ad18;
    m_fillingOrderTable = true;
    for (i = first; i < mNumOuterLotInstances; i++) {
        EInstance *instance = mInstances[i];
        instance->field_0x4 = instance->VisibilityTest(*mWindow);
    }
    for (i = first; i < mNumOuterLotInstances; i++) {
        if (mInstances[i]->field_0x4 & 1)
            continue;
        mInstances[i]->Draw(DrawData(this));
        g_extraRasterModes = 0;
    }

    for (i = 0; i < mNumRoofs; i++) {
        EIStaticSubModel *roof = (EIStaticSubModel *)mRoofs[i];
        const EBound3 *bounds = roof->GetBounds();
        int visible = mWindow->Test(*bounds);
        if (!(visible & 1)) {
            f32 alpha = roof->GetInstAlpha();
            if (visible & 4)
                roof->SetInstAlpha(alpha - _dt * 4.0f);
            else if ((visible & 2) || g_lineFade.IsLineIntersected(*bounds) || g_lineFade.IsInterestPointInside2D(*bounds))
                roof->SetInstAlpha(alpha - 2.0f * _dt);
            else if (alpha < 1.0f)
                roof->SetInstAlpha(alpha + _dt * 3.0f);
            EVec3 &centre = *(EVec3 *)&roof->mData.mBoundSphere;
            for (int axis = 0; axis < 2; axis++) {
                if (eye[axis] < bounds->mMin[axis])
                    centre[axis] = bounds->mMin[axis];
                else if (eye[axis] > bounds->mMax[axis])
                    centre[axis] = bounds->mMax[axis];
                else
                    centre[axis] = eye[axis];
            }
            roof->Draw(DrawData(this));
        }
    }

    for (i = 0; i < mNumDrawnInstances; i++) {
        if (mDrawnInstances[i]->GetInstAlpha() != 0.0f)
            mDrawnInstances[i]->Draw(DrawData(this));
    }

    mNumDrawnMidLotInstances = 0;
    for (i = 0; i < mNumMidLotInstances; i++) {
        EMidLotInstance *instance = mMidLotInstances[i];
        instance->field_0x4 = instance->VisibilityTest(*mWindow);
        f32 time = instance->mFrontPlaneFade == 1 ? _dt : 10.0f;
        f32 lowest = 0.0f;
        const EBound3 *bounds = instance->GetBounds();
        if (!_globals.mEnableMidlotFadeFlags
            && (bounds->Width() > 10.0f || bounds->Height() > 10.0f || bounds->Depth() > 10.0f)) {
            if (instance->mObjectType != 12)
                instance->field_0x4 = 0;
        }
        if (instance->field_0x4 & 1)
            continue;
        bool faded = false;
        if (instance->mInterestFade && instance->field_0x4 != 1
            && bounds->mMax.z > g_pyramidFade.GetExcludeFromFadeHeight()
            && !g_pyramidFade.IsOutsideFadeVolume((EInstance *)0xFFFFFFFF, *bounds)) {
            instance->field_0x4 |= 2;
            faded = true;
            lowest = g_pyramidFade.GetAlphaMin();
            if (g_pyramidFade.GetInstantFade() == 1)
                time = 1.0e8f;
        }
        if (instance->mFrontPlaneFade) {
            f32 alpha = instance->GetInstAlpha();
            if (instance->field_0x4 & 4) {
                instance->SetInstAlpha(alpha - 4.0f * time);
            } else if (instance->field_0x4 & 2) {
                f32 faint = alpha - 2.0f * time;
                if (faint < lowest)
                    faint = lowest;
                instance->SetInstAlpha(faint);
            } else if (alpha < 1.0f) {
                instance->SetInstAlpha(alpha + 3.0f * time);
            }
        } else if (faded) {
            f32 alpha = instance->GetInstAlpha() - 2.0f * time;
            if (alpha < lowest)
                alpha = lowest;
            instance->SetInstAlpha(alpha);
        } else {
            instance->SetInstAlpha(1.0f);
        }
        if (instance->GetInstAlpha() != 0.0f) {
            mNumDrawnMidLotInstances++;
            instance->Draw(erc);
        }
    }
    if (mNumMidLotInstances)
        TreeBranchManager::GetManager()->Draw(erc);

    for (i = 0; i < mWallPosts.mNumPosts; i++) {
        WallPostInstance *post = mWallPosts.mPosts[i];
        if (!post)
            continue;
        if (post->mOwner && post->mOwner->GetISimInstance())
            post->mMatrix[3].z = post->mOwner->GetISimInstance()->mAnimMatrix[3].z;
        int visible = post->VisibilityTest(*mWindow);
        f32 time = _dt;
        f32 lowest = 0.0f;
        const EBound3 *bounds = post->GetBounds();
        if (visible & 1)
            continue;
        if (visible == 0 && bounds->mMax.z > g_pyramidFade.GetExcludeFromFadeHeight()
            && !g_pyramidFade.IsOutsideFadeVolume((EInstance *)0xFFFFFFFF, *bounds)) {
            visible |= 2;
            lowest = g_pyramidFade.GetAlphaMin();
            if (g_pyramidFade.GetInstantFade() == 1)
                time = 1.0e8f;
        }
        f32 alpha = post->GetInstAlpha();
        if (visible & 4) {
            post->SetInstAlpha(alpha - 4.0f * time);
        } else if (visible & 2) {
            f32 faint = alpha - 2.0f * time;
            if (faint < lowest)
                faint = lowest;
            post->SetInstAlpha(faint);
        } else if (alpha < 1.0f) {
            post->SetInstAlpha(alpha + 3.0f * time);
        }
        if (post->GetInstAlpha() != 0.0f)
            post->Draw(erc);
    }

    DrawShadows(mShadowCasters, first, false);

    while (mHouseObjects) {
        EOrderTableData *next = mHouseObjects->mNext;
        InsertInOrderTable(*mHouseObjects);
        mHouseObjects = next;
    }

    if (_globals.mHouse && GetWeatherManager()->IsRaining()) {
        for (int i = 0; i < 1; i++) {
            EIFloor *floor = (EIFloor *)mFloors[i];
            if (floor && !floor->mOutOfSight) {
                floor->field_0x138 = 0;
                floor->DrawStencil(DrawData(this), 1);
            }
        }
        erc->Stencil(0, 0, 0);
    }

    EVec3 ambient(GetLightGrid()->GetRoomData(0).mAmbient.mColor);
    f32 brightest = ambient.x;
    if (brightest < ambient.y)
        brightest = ambient.y;
    if (brightest < ambient.z)
        brightest = ambient.z;
    brightest = 1.0f / brightest;
    ambient *= brightest;
    Effects::EffectsManager::GetSingleton()->SetAmbientColor(ambient);
    Effects::EffectsManager::GetSingleton()->Update(_gamedt);
    GameEffectsManager::GetSingleton()->PreRender();
    SequenceManager::GetSingleton()->RenderSequence(erc);
    m_fillingOrderTable = false;
    DrawOrderTableSlot(mFloorEntries[mNumRooms]);
    DrawOrderTable();
    gScreenshotWriter.DrawFog(erc);
}

// Whether the instance is only in rooms that the camera sees into through a wall's top, and too low
// for that.
bool ERLevel::ObjectShouldBeOccluded(EInstance *instance)
{
    s16 room;
    s16 side;
    s16 otherSide = 0;
    bool occluded = false;
    instance->GetLocationId(room, side);
    if (room < 0)
        return true;
    if (side < 1)
        return false;
    if (instance->field_0x20) {
        instance->GetOtherSide(room, otherSide);
        if (otherSide < 1)
            return false;
    }
    for (int i = 0; i < 2; i++) {
        if (i == 0)
            room = side;
        else if (instance->field_0x20)
            room = otherSide;
        else
            return occluded;
        EIFloor *floor = (EIFloor *)mFloors[room];
        if (!floor)
            return false;
        EBound3 bounds(*instance->GetBounds());
        if (bounds.mMax.z < floor->mOcclusionHeight)
            occluded = true;
    }
    // BUG: an instance with two sides is never occluded, whatever the loop found.
    return false;
}

static inline f32 ClampColor(f32 value)
{
    return value >= 0.0f ? value <? 2.0f : 0.0f;
}

// The point lights' own colours, before anything dims them, and the portal lights that they make.
static inline void EvaluateFullLights(ELightGrid *grid)
{
    for (int i = grid->mFirstPoint; i < grid->mEndPoint; i++) {
        ELightGrid::LightData &light = grid->mLights[i];
        const EVec3 &color = light.mLight->GetColor();
        light.mColor.x = ClampColor(color.x);
        light.mColor.y = ClampColor(color.y);
        light.mColor.z = ClampColor(color.z);
    }
    grid->EvaluatePortalLights(grid->mFirstPortal, grid->mEndPortal);
}

// Until the grid is done with its quiet evaluations: the floors are lit by the lights' full colours,
// and then the lights are worked out as they are. The Wii has only the floors.
void ERLevel::UpdatePerRoomData()
{
    if (!field_0x2ad10) {
        EvaluateFullLights(GetLightGrid());
        UpdateFloorLighting();
        GetLightGrid()->EvaluatePointLights(GetLightGrid()->mFirstPoint, GetLightGrid()->mEndPoint);
        GetLightGrid()->EvaluatePortalLights(GetLightGrid()->mFirstPortal, GetLightGrid()->mEndPortal);
        if (GetLightGrid()->field_0x2abfc)
            field_0x2ad10 = 1;
    }
}

// The player's shadow, on the lots' models. The other casters get theirs elsewhere.
void ERLevel::DrawShadows(const ENodeList &casters, int first, bool all)
{
    ISimInstance *player = 0;
    if (_globals.mPlayerPerson && _globals.mPlayerPerson->GetPerson())
        player = (ISimInstance *)_globals.mPlayerPerson->GetPerson()->mESimPerson;
    if (player) {
        ERenderSurfaceDef def;
        def.mXSize = 256;
        def.mYSize = 256;
        def.mFormat = 0x102;
        def.field_0x18 = 0;
        def.mClearColor = EVec3(0.0f);
        gScreenshotWriter.mShadowSurface = _pGfx->CreateRenderSurface(def);
        for (NLIteratorPtrType *node = casters.Head(); node; node = node->mNext) {
            EInstance *instance = (EInstance *)node->mValue;
            if (instance && instance == player->GetShadow()) {
                if (DrawShadowMask(instance, true)) {
                    DrawOuterLotInstancesWithShadow(first, all);
                    DrawInstancesWithShadow(mShadowReceivers);
                }
            }
        }
        _pGfx->Destroy(gScreenshotWriter.mShadowSurface);
    }
}

// The Wii draws the receivers again under the shadow's texture.
void ERLevel::DrawInstancesWithShadow(const ENodeList &)
{
}
