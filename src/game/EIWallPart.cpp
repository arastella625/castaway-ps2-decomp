#define CTILEPT_DECLARE_ONLY
#define EIWALLPART_OUT_OF_LINE
#include "game/EIWallPart.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/eastl.h"
#include "base/core/EContainerStream.h"
#include "engine/utility/Fade.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/manager/EModelManager.h"
#include "engine/manager/EShaderManager.h"
#include "engine/resource/ERModel.h"
#include "game/EHouse.h"
#include "game/level/EResource.h"

// Wii: two wall types (0x15 and 0x1F) and any faded part let the view through.
bool EIWallPart::IsOpaque()
{
    if (mFade < 1.0f || mWallType[0] == 0x1f || mWallType[0] == 0x15)
        return false;
    return true;
}

void *EIWallPart::operator new(unsigned int size)
{
    void *block = MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
    memset(block, 0, size);
    return block;
}

// The two ends, pulled in along the normal by 0.05.
void EIWallPart::GetPoints(EVec2 &start, EVec2 &end)
{
    start = EVec2(mStart.x - mNormal.x * 0.05f, mStart.y - mNormal.y * 0.05f);
    end = EVec2(mEnd.x - mNormal.x * 0.05f, mEnd.y - mNormal.y * 0.05f);
}

void EIWallPart::GetNormal(EVec2 &normal)
{
    normal = mNormal;
}

// The new wallpaper replaces both of the wall's wallpaper shaders; the part keeps a reference
// to it.
void EIWallPart::ChangeWallpaper(u32 shader)
{
    EResource *res = _shaderman.AddRef(shader, 0, 0);
    ChangeShader(0x2B7EF272, shader);
    ChangeShader(0xC26D593A, shader);
    RESOURCE_DELREF(mWallpaper);
    mWallpaper = res;
}

// The wallpaper, or else the first shader of the wall's own model.
EResource *EIWallPart::GetWallpaperShader()
{
    if (mWallpaper)
        return mWallpaper;
    ERModel *model = mData.mModel;
    if (!model || !model->mSubModels.GetCount() || !model->mSubModels.mData[0].mShaders.GetCount())
        return 0;
    return (EResource *)model->mSubModels.mData[0].mShaders.mData[0].mShader;
}

// Only a wall at the top location gets a shadow model: its own model when outside is on both
// sides, a remapped one when a room is on one side only.
void EIWallPart::GetShadowModel()
{
    u32 id = 0;
    s16 location, sub;
    GetLocationId(location, sub);
    if (location == 0) {
        if (mRooms[0] == 0 && mRooms[1] == 0)
            id = mData.mModelID;
        else if (mRooms[0] == 0 || mRooms[1] == 0)
            id = RemapWallShadowId(mData.mModelID);
    }
    if (id)
        mShadowModel = _modelman.AddRef(id, 0, 0);
}

void EIWallPart::SafeDelete()
{
    delete this;
}

const ETypeInfo *EIWallPart::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *EIWallPart::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 EIWallPart::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 EIWallPart::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void EIWallPart::RealizeShaderTuning()
{
}

// A wall seen from behind is not hidden from the level, only marked as not visible.
int EIWallPart::VisibilityTest(E3DWindow &window)
{
    const EVec3 &look = window.mPosition;
    if (look.x * mNormal.x + look.y * mNormal.y - mDistance < 0.0f) {
        SetVisible(false);
        return 1;
    }
    int visible = window.Test(*GetBounds());
    SetVisible(visible != 1);
    return visible;
}

void EIWallPart::Draw(ELevelDrawData &data)
{
}

EIWallPart::~EIWallPart()
{
    if (mShadowModel) {
        mShadowModel->DelRef();
        mShadowModel = 0;
    }
    if (mLevel)
        mLevel->RemoveWall(this);
    RESOURCE_DELREF(mWallpaper);
}

void EIWallPart::SetVisible(bool visible)
{
    u32 flags = mInstanceFlags;
    if (visible)
        flags |= 1;
    else
        flags &= ~1;
    mInstanceFlags = flags;
}

// 0x31BB58. Without force, a wall that has finished fading keeps its type.
void EIWallPart::SetWallState(int mode, bool force)
{
    if (!force) {
        if (mWallType[0] == 0x1b && mode == 0 && mAlpha[0] == 1.0f)
            return;
        if (mWallType[0] == 0x15 && mode == 2 && mAlpha[0] == 0.0f)
            return;
    }
    if (mode == 0) {
        mWallType[0] = 0x1b;
        mAlpha[0] = 1.0f;
    } else if (mode == 1) {
        mWallType[0] = 0x1f;
    } else {
        mAlpha[0] = 0.0f;
        mWallType[0] = 0x15;
    }
}

// 0x31B3A0. The tile, or for a diagonal the one its side faces.
void EIWallPart::GetPoint(CTilePt &tile, bool acrossDiagonal)
{
    tile = mTile;
    if ((mSegment & 0x30) && acrossDiagonal) {
        switch (mSide) {
        case 1:
            tile = CTilePt(mTile.GetXOutOfLine() + 1, mTile.GetYOutOfLine() - 1, 1);
            break;
        case 3:
            tile = CTilePt(mTile.GetXOutOfLine() - 1, mTile.GetYOutOfLine() + 1, 1);
            break;
        case 2:
            tile = CTilePt(mTile.GetXOutOfLine() - 1, mTile.GetYOutOfLine() - 1, 1);
            break;
        case 4:
            tile = CTilePt(mTile.GetXOutOfLine() + 1, mTile.GetYOutOfLine() + 1, 1);
            break;
        }
    }
}

// 0x31DDB8. The first two arguments are not used; the Wii's body has the same global fades.
bool EIWallPart::DoFadeCollisonWallList(PyramidFade &fade, EVec3 &pos, TNodeList<EIWallPart *> &parts)
{
    bool faded = false;
    f32 alpha = 1.0f;
    NLIteratorPtrType *node = parts.Head();
    while (node) {
        EIWallPart *part = TNodeList<EIWallPart *>::GetValue(node);
        if (part->mNoFade) {
            alpha = 1.0f;
        } else {
            EBound3 bounds(*part->GetBounds());
            f32 boxAlpha = g_interestFade.CalcAlpha(bounds);
            alpha = g_heightFade.GetWallAlpha(boxAlpha);
        }
        part->mAlpha[0] = alpha;
        if (alpha == 1.0f) {
            part->SetWallState(0, false);
        } else {
            faded = true;
            part->SetWallState(alpha > 0.0f ? 1 : 2, false);
        }
        node = node->mNext;
    }
    return faded;
}

// The tiles on the wall part's two sides.
void EIWallPart::GetPoints(CTilePt &first, CTilePt &second, bool acrossDiagonal)
{
    GetPoint(first, acrossDiagonal);
    if (mSegment & 0x30) {
        switch (mSide) {
        case 1:
            second = CTilePt(mTile.GetXOutOfLine() - 1, mTile.GetYOutOfLine() + 1, 1);
            break;
        case 3:
            second = CTilePt(mTile.GetXOutOfLine() + 1, mTile.GetYOutOfLine() - 1, 1);
            break;
        case 2:
            second = CTilePt(mTile.GetXOutOfLine() + 1, mTile.GetYOutOfLine() + 1, 1);
            break;
        case 4:
            second = CTilePt(mTile.GetXOutOfLine() - 1, mTile.GetYOutOfLine() - 1, 1);
            break;
        }
    } else {
        switch (mSegment) {
        case 8:
            second = CTilePt(mTile.GetXOutOfLine(), mTile.GetYOutOfLine() + 1, 1);
            break;
        case 4:
            second = CTilePt(mTile.GetXOutOfLine() + 1, mTile.GetYOutOfLine(), 1);
            break;
        case 2:
            second = CTilePt(mTile.GetXOutOfLine(), mTile.GetYOutOfLine() - 1, 1);
            break;
        case 1:
            second = CTilePt(mTile.GetXOutOfLine() - 1, mTile.GetYOutOfLine(), 1);
            break;
        }
    }
}

void EIWallPart::SetOrient(const EMat4 &orient)
{
    mNormal.x = mLocalNormal.x * orient.m[0][0] + mLocalNormal.y * orient.m[1][0];
    mNormal.y = mLocalNormal.x * orient.m[0][1] + mLocalNormal.y * orient.m[1][1];
    EVec2 point;
    point.x = mLocalPoint.x * orient.m[0][0] + mLocalPoint.y * orient.m[1][0] + orient.m[3][0];
    point.y = mLocalPoint.x * orient.m[0][1] + mLocalPoint.y * orient.m[1][1] + orient.m[3][1];
    mDistance = point.x * mNormal.x + point.y * mNormal.y;
    mStart.x = mLocalStart.x * orient.m[0][0] + mLocalStart.y * orient.m[1][0] + orient.m[3][0];
    mStart.y = mLocalStart.x * orient.m[0][1] + mLocalStart.y * orient.m[1][1] + orient.m[3][1];
    mStart.z = 0.0f;
    mEnd.x = mLocalEnd.x * orient.m[0][0] + mLocalEnd.y * orient.m[1][0] + orient.m[3][0];
    mEnd.y = mLocalEnd.x * orient.m[0][1] + mLocalEnd.y * orient.m[1][1] + orient.m[3][1];
    mEnd.z = 0.0f;
    EIStaticModel::SetOrient(orient);
}

#ifdef NON_MATCHING
#include "engine/utility/Log2.h"
#include "game/GameData.h"
#include "game/ISimInstance.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/cXObject.h"

// Wii: IsDoorStyle and IsWindowStyle, functions there.
static inline int IsDoorStyle(int style)
{
    return style == 3 || style == 5 || style == 6 || style == 0xf || style == 0x17;
}
static inline int IsWindowStyle(int style)
{
    return style == 0x16;
}

// Wii's name: the wall models, a row for each kind of wall. The row's fields are ours: the models by
// how the wall ends, and the portal type of a door or window in it.
struct WallTableRow {
    u32 mModels[9];
    int mPortalType;
};
struct WallTable {
    WallTableRow mPlain;       // 0x000
    WallTableRow mDoors[4];    // 0x028  by the object definition's entry 0x51
    WallTableRow mWindows[10]; // 0x0c8
};
extern WallTable g_wallTable;           // 0x49AB00
extern WallTableRow g_diagonalWallTable; // 0x49AD58  on a tile with a diagonal wall. Name ours

// Wii's name: how a wall ends, by the segment's bit; the last two are the diagonals.
extern int (*_wallEndCapFnTab[])(const CTilePt &tile, const TileWalls &walls, int segment, int side); // 0x49AA38

// 0x31B718: 17 of 272 words differ. The game reaches the second iterator's address from the stack
// pointer each time and keeps the neighbouring tile's in $s4; this keeps the iterator's, and the tile
// parameter moves from $s5 to $s3. As a for loop the inner search costs 14 more words. Tried: for and
// while in both loops, continue, a helper variable, the flag in the condition, goto out of both.
u32 EIWallPart::GetWallModelId(const CTilePt &tile, TileWalls &walls, int segment, int side, f32 &rotation)
{
    mWallModelID = 0;
    int index = log2down(segment);
    if ((u32)(side - 3) <= 1)
        index += 2;
    int cap = _wallEndCapFnTab[index](tile, walls, segment, side);
    rotation = index * -1.57079637f;
    int style = walls.GetStyle(segment);
    if (IsDoorStyle(style)) {
        walls.HasDiagonal();
        cXObject *door = 0;
        for (ObjectIterator it(tile, ObjectIterator::kAll); !it.finished(); ++it) {
            door = *it;
            if (door->GetPortal())
                break;
        }
        if (door) {
            if (!door->GetPortal()) {
                mWallModelID = g_wallTable.mPlain.mModels[cap];
                walls.SetStyle(1, segment);
            } else {
                int kind = door->GetDef()[0x51];
                int portalType = g_wallTable.mDoors[kind].mPortalType;
                mWallModelID = g_wallTable.mDoors[kind].mModels[cap];
                ((ISimInstance *)door->GetISimInstance())->SetPortalType(portalType);
            }
        } else {
            mWallModelID = g_wallTable.mPlain.mModels[cap];
        }
    } else if (IsWindowStyle(style)) {
        walls.HasDiagonal();
        cXObject *window = 0;
        for (ObjectIterator it(tile, ObjectIterator::kAll); !it.finished(); ++it) {
            window = *it;
            if (window->GetPortal()) {
                ObjSelector *master = window->GetSelector()->GetMasterSelector();
                bool found = false;
                CTilePt adjacent;
                adjacent.mX = tile.mX;
                adjacent.mY = tile.mY;
                adjacent.mLevel = tile.mLevel;
                TileWalls::GetAdjacentTile(segment, &adjacent);
                {
                    ObjectIterator other(adjacent, ObjectIterator::kAll);
                    goto test;
                next:
                    ++other;
                test:
                    if (!other.finished()) {
                        cXObject *object = *other;
                        if (!object->GetPortal() || object->GetSelector()->GetMasterSelector() != master)
                            goto next;
                        found = true;
                    }
                }
                if (found)
                    break;
            }
        }
        if (!_gd.IsAuthorMode() && (!window || !window->GetPortal())) {
            mWallModelID = g_wallTable.mPlain.mModels[cap];
        } else if (window) {
            if (!window->GetPortal()) {
                mWallModelID = g_wallTable.mPlain.mModels[cap];
                walls.SetStyle(1, segment);
            } else {
                int kind = window->GetDef()[0x51];
                int portalType = g_wallTable.mWindows[kind].mPortalType;
                mWallModelID = g_wallTable.mWindows[kind].mModels[cap];
                ((ISimInstance *)window->GetISimInstance())->SetPortalType(portalType);
                mHasWindow = 1;
            }
        } else {
            mWallModelID = g_wallTable.mPlain.mModels[cap];
        }
    } else {
        if (!walls.HasDiagonal())
            mWallModelID = g_wallTable.mPlain.mModels[cap];
        else
            mWallModelID = g_diagonalWallTable.mModels[cap];
    }
    return _modelman.GetSize(mWallModelID);
}
#endif
