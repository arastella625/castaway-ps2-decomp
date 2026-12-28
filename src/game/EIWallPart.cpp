#define CTILEPT_DECLARE_ONLY
#include "game/EIWallPart.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/eastl.h"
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
    ERModel *model = mModel;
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
            id = mModelID;
        else if (mRooms[0] == 0 || mRooms[1] == 0)
            id = RemapWallShadowId(mModelID);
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
