#define CTILEPT_DECLARE_ONLY
#include "common/EGlobal.h"
#include "common/eastl.h"
#include "engine/graphics/ESubModel.h"
#include "engine/resource/ERModel.h"
#include "game/EHouse.h"
#include "game/ERoomWall.h"
#include "game/EIWallPartInline.h"
#include "game/level/ERLevel.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/FixedWorld.h"

int RemapWallId(int segment);                         // 0x349268
u32 RemapWallpaperId(u32 id);                         // 0x3492A0
void WallLocation(u32 id, bool a, s16 &room, s16 &group); // 0x347ED0

// The game calls memcpy for sixteen bytes; the compiler's own would copy them in place.
extern "C" void *CallMemcpy(void *to, const void *from, unsigned int size) __asm__("memcpy");

// Wii: EWallSetup, where a wall segment's model goes on its tile, by RemapWallId.
struct EWallSetup {
    f32 mOffsetY;      // 0x00  names ours
    f32 mOffsetX;      // 0x04
    f32 mEighthTurns;  // 0x08
    u32 field_0xc;     // 0x0c

    EWallSetup(const EWallSetup &other) { CallMemcpy(this, &other, sizeof(EWallSetup)); }
};
extern EWallSetup g_wallConfigs[];   // 0x514B50  Wii's name
extern u32 kWallShaderOrder[]; // 0x49AA78  Wii's name

// Wii: EMat4::SwapXY, inlined on PS2.
static inline void SwapXY(EMat4 &mat)
{
    for (int i = 0; i < 4; i++) {
        f32 x = mat.m[i][0];
        mat.m[i][0] = mat.m[i][1];
        mat.m[i][1] = x;
    }
}

static inline void Set(EVec2 &v, f32 x, f32 y)
{
    v.x = x;
    v.y = y;
}
static inline void Set(EVec2 &v, f32 value) { v.x = v.y = value; }

// A piece of fence of a style on a tile. A diagonal takes the longer model.
EIFenceWall::EIFenceWall(int &segment, CTilePt &tile, int style)
{
    m_fenceCount++;
    mTile = tile;
    bool diagonal = segment == 0x10 || segment == 0x20;
    u32 model = 0;
    switch (style) {
    case 2:
        model = diagonal ? 0xBC6B00F6 : 0xD40A4B23;
        break;
    case 12:
        model = diagonal ? 0x94A968B0 : 0xD0BFC632;
        break;
    case 13:
        model = diagonal ? 0x53FC260C : 0x3E9E686E;
        break;
    case 14:
        model = diagonal ? 0xBC6B00F6 : 0xD40A4B23;
        break;
    case 16:
        model = diagonal ? 0xEA1D1663 : 0xE3E85369;
        break;
    }
    SetModel(model, false, 0, 0);
    mShadowModel = 0;
    EMat4 mat;
    EWallSetup setup(g_wallConfigs[RemapWallId(segment)]);
    EVec2 house = _globals.mHouse->mPos;
    mat.Id();
    mat.RotateZ(setup.mEighthTurns * 0.7853982f);
    mat.PostTranslate(EVec3(tile.mX + setup.mOffsetX + house.x, tile.mY + setup.mOffsetY + house.y, 0.0f));
    SwapXY(mat);
    SetOrient(mat);
    CTilePt first, second;
    GetPoints(first, second, true);
    FTilePt from = first.ToFTilePt();
    FTilePt to = second.ToFTilePt();
    mRooms[0] = gFixedWorld->ResolveRoomID(from, 1);
    mRooms[1] = gFixedWorld->ResolveRoomID(to, 1);
    GetShadowModel();
    _globals.mHouse->mLevel->InsertWall(this, mShadowModel != 0);
}

EIWallPart::EIWallPart()
{
    mWallType[0] = 0xff;
    field_0x390 = 0xff;
    mSide = 0;
    mSegment = 0;
    mWallpaper = 0;
    field_0x3b0 = 0;
    mRooms[0] = 0;
    mRooms[1] = 0;
    mShadowModel = 0;
    mIsWall = 1;
    mHasWindow = 0;
    Set(mLocalNormal, 0.0f);
    Set(mLocalPoint, 0.0f);
    Set(mLocalStart, 0.0f);
    Set(mLocalEnd, 0.0f);
    RegisterThisSideFn(mRooms[0], WallLocation);
    for (int i = 0; i < 5; i++) {
        mOrderedShaders[i] = 0;
        mOrderedIndices[i] = 0;
    }
}

// Finds the model's shader for each step of the walls' drawing order.
void EIWallPart::OptimizeOrderTable()
{
    int i;
    ESubModel &model = mData.mModel->mSubModels[0];
    for (i = 0; i < 5; i++) {
        mOrderedShaders[i] = 0;
        mOrderedIndices[i] = 0;
    }
    for (i = 0; i < 5; i++) {
        int count = model.mShaders.GetCount();
        for (int j = 0; j < count; j++) {
            ESubModelShader &shader = model.mShaders[j];
            if (shader.mShaderId == kWallShaderOrder[i]) {
                if (mOrderedShaders[i])
                    return;
                mOrderedShaders[i] = &shader;
                mOrderedIndices[i] = j;
                break;
            }
        }
    }
}

// One side of a wall on a tile: its model, its wallpaper, the rooms on both sides and its shadow.
EIWallPart::EIWallPart(TileWalls &walls, int segment, int side, const CTilePt &tile)
{
    mWallType[0] = 0xff;
    field_0x390 = 0xff;
    mFrontPlaneFade = 0;
    mIsWall = 1;
    mWallpaper = 0;
    mSegment = segment;
    mSide = side;
    mTile = tile;
    field_0x3b0 = 0;
    mShadowModel = 0;
    mIsWall = 1;
    mHasWindow = 0;
    f32 rotation = 0.0f;
    GetWallModelId(tile, walls, segment, side, rotation);
    if (!mWallModelID)
        return;
    SetModel(mWallModelID, false, 0, 0);
    OptimizeOrderTable();
    u32 paper = RemapWallpaperId(walls.GetPattern(segment, side));
    if (paper)
        ChangeWallpaper(paper);
    if (walls.HasDiagonal()) {
        Set(mLocalNormal, -0.70710677f);
        Set(mLocalPoint, 0.0f);
    } else {
        Set(mLocalNormal, 0.0f, 1.0f);
        Set(mLocalPoint, 0.0f, -0.5f);
    }
    if (walls.HasDiagonal()) {
        Set(mLocalStart, -0.5f, 0.45f);
        Set(mLocalEnd, 0.45f, -0.5f);
    } else {
        Set(mLocalStart, -0.5f, -0.45f);
        Set(mLocalEnd, 0.5f, -0.45f);
    }
    EMat4 mat;
    mat.Id();
    mat.Translate(EVec3(tile.mY + _globals.mHouse->mPos.y, tile.mX + _globals.mHouse->mPos.x, 0.0f));
    mat.PreRotateZ(rotation);
    SetOrient(mat);
    CTilePt first, second;
    GetPoints(first, second, true);
    FTilePt from = first.ToFTilePt();
    FTilePt to = second.ToFTilePt();
    mRooms[0] = gFixedWorld->ResolveRoomID(from, 1);
    mRooms[1] = gFixedWorld->ResolveRoomID(to, 1);
    RegisterThisSideFn(mRooms[0], WallLocation);
    GetShadowModelInline();
    _globals.mHouse->mLevel->InsertWall(this, mShadowModel != 0);
}
