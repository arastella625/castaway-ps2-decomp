#include "base/core/ENodeList.h"
#include "common/EBound3.h"
#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/ISimInstance.h"
#include "game/interactor/Interactor.h"
#include "game/level/EMidLotInstance.h"
#include "game/level/ERLevel.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"

inline int cXObject::GetTreeID(ObjEntryPoint entry)
{
    return mSelector->GetFnTable()->HasFunction(entry);
}

inline bool cXObject::IsDoor()
{
    bool door = false;
    if (GetTypeOutOfLine() == 8 && GetHeightOutOfLine() == 2 && (s16)GetTreeID(kObjEntryPortal) != 0)
        door = true;
    return door;
}

inline bool cXObject::IsGate()
{
    bool gate = false;
    if (GetTypeOutOfLine() == 8 && GetHeightOutOfLine() == 1 && (s16)GetTreeID(kObjEntryPortal) != 0)
        gate = true;
    return gate;
}

inline bool cXObject::IsWindow()
{
    bool window = false;
    if (GetTypeOutOfLine() == 8 && (s16)GetTreeID(kObjEntryPortal) == 0)
        window = true;
    return window;
}

inline void WallPostStorage::Allocate()
{
    if (mWidth && mHeight) {
        mWidth++;
        mHeight++;
    }
    mNumPosts = mWidth * mHeight;
    if (mNumPosts) {
        mPosts = new WallPostInstance *[mNumPosts];
        for (u32 i = 0; i < mNumPosts; i++)
            mPosts[i] = 0;
    }
}

inline void WallPostCollection::Initialize()
{
    if (!mInitialized) {
        mInitialized = true;
        mModels[0][0] = 0x90D362C1;
        mModels[0][1] = 0xA16E4542;
        mModels[0][2] = 0x0D55791F;
        mModels[0][3] = 0xCD965DA3;
        mModels[1][0] = 0x2E30C759;
        mModels[1][1] = 0xFD99ABF7;
        mModels[1][2] = 0x7A5CB6DC;
        mModels[1][3] = 0x0314A7A3;
        mModels[2][0] = 0xD888A0BC;
        mModels[2][1] = 0x0B21CC12;
        mModels[2][2] = 0x8CE4D139;
        mModels[2][3] = 0xF5ACC046;
        if (!mPosts)
            Allocate();
    }
}

// Where two objects want a post on the same corner, the higher of the two heights and styles wins,
// and a post that changes is made again.
void WallPostCollection::SetPost(const EVec3 &position, PostHeight height, PostStyle style, cXObject *object)
{
    u8 x = (int)position.x;
    u8 y = (int)position.y;
    WallPostInstance *post = Get(x, y);
    if (!post) {
        post = new WallPostInstance(height, style, mLevel);
        Set(x, y, post);
        post->mOwner = object;
        post->mPost.mScale.x = 1.0f;
        post->mPost.mScale.y = 1.0f;
        post->mPost.mScale.z = 1.0f;
        post->mPost.mRotation = EVec3(0.0f);
        post->mPost.mPosition = position;
        post->mPost.mCharacterID = 0;
    } else {
        if (style < post->mStyle)
            style = (PostStyle)post->mStyle;
        if (height < post->mHeight)
            height = (PostHeight)post->mHeight;
        if (post->mHeight == height && post->mStyle == style) {
            post->mOwner = object;
            return;
        }
        post->SafeDelete();
        post = new WallPostInstance(height, style, mLevel);
        Set(x, y, post);
        post->mOwner = object;
        post->mPost.mScale.x = 1.0f;
        post->mPost.mScale.y = 1.0f;
        post->mPost.mScale.z = 1.0f;
        post->mPost.mRotation = EVec3(0.0f);
        post->mPost.mPosition = position;
        post->mPost.mCharacterID = 0;
    }
    post->mPost.mModelID = mModels[height][style];
    post->Init();
}

// The two ends of the tile edge an object in a wall stands on, by the way it faces.
void WallPostCollection::FindWallBounds(cXObject *object, EBound3 &bounds)
{
    if (!(object->IsStructure() || object->IsDoor() || object->IsGate()))
        object->IsWindow();
    s16 direction = object->GetData(1);
    f32 x = object->GetLocationRef().mY * 0.0625f;
    f32 y = object->GetLocationRef().mX * 0.0625f;
    switch (direction) {
    case 0:
        bounds.mMin.x = (int)x;
        bounds.mMin.y = (int)(y - 0.5f);
        bounds.mMax.x = (int)x;
        bounds.mMax.y = (int)(y + 0.5f);
        break;
    case 2:
        bounds.mMin.x = (int)(x - 0.5f);
        bounds.mMin.y = (int)(y + 1.0f);
        bounds.mMax.x = (int)(x + 0.5f);
        bounds.mMax.y = (int)(y + 1.0f);
        break;
    case 4:
        bounds.mMin.x = (int)(x + 1.0f);
        bounds.mMin.y = (int)(y - 0.5f);
        bounds.mMax.x = (int)(x + 1.0f);
        bounds.mMax.y = (int)(y + 0.5f);
        break;
    case 6:
        bounds.mMin.x = (int)(x - 0.5f);
        bounds.mMin.y = (int)y;
        bounds.mMax.x = (int)(x + 0.5f);
        bounds.mMax.y = (int)y;
        break;
    case 1:
    case 3:
    case 5:
    case 7:
        break;
    }
    bounds.mMin.z = 0.0f;
    bounds.mMax.z = 0.0f;
}

// Marks every post, sets one at each end of the walls, doors, windows, gates and roofs that stand
// on the lot, other than `object`, and deletes the posts nothing claimed.
void WallPostCollection::UpdateWallPosts(cXObject *object)
{
    Initialize();
    EIObjectMan *manager = _globals.mHouse->mObjects;
    ENodeList objects(true);
    manager->GetObjects(objects);
    for (int i = 0; i < mNumPosts; i++) {
        if (mPosts[i]) {
            mPosts[i]->mOwner = 0;
            mPosts[i]->mStyle = 0;
        }
    }
    for (NLIteratorPtrType *node = objects.Head(); node; node = node->mNext) {
        cXObject *other = ((ISimInstance *)node->mValue)->mObject;
        if (!other->IsMultiTile() || !other->IsInWorldOutOfLine() || other == object || (other->mVars[8] & 1))
            continue;
        PostStyle style = kPostStyle0;
        switch (other->GetStyle()) {
        case 1:
            break;
        case 2:
            style = kPostStyle1;
            break;
        case 3:
            style = kPostStyle2;
            break;
        case 4:
            style = kPostStyle3;
            break;
        }
        if (other->IsRoof()) {
            EBound3 bounds(0.0f);
            FindRoofBounds(other, bounds);
            EVec3 position;
            position.x = bounds.mMin.x;
            position.y = bounds.mMin.y;
            position.z = 0.0f;
            SetPost(position, kPostRoof, style, other);
            position.x = bounds.mMin.x;
            position.y = bounds.mMax.y;
            SetPost(position, kPostRoof, style, other);
            position.x = bounds.mMax.x;
            position.y = bounds.mMin.y;
            SetPost(position, kPostRoof, style, other);
            position.x = bounds.mMax.x;
            position.y = bounds.mMax.y;
            SetPost(position, kPostRoof, style, other);
        } else if (other->IsStructure() || other->IsWindow() || other->IsDoor() || other->IsGate()) {
            PostHeight height = other->GetDefOutOfLine()[0x1c] != 1 ? kPostFull : kPostLow;
            EBound3 bounds(0.0f);
            FindWallBounds(other, bounds);
            SetPost(bounds.mMin, height, style, other);
            SetPost(bounds.mMax, height, style, other);
        }
    }
    for (int j = 0; j < mNumPosts; j++) {
        if (mPosts[j] && !mPosts[j]->mOwner) {
            mPosts[j]->SafeDelete();
            mPosts[j] = 0;
        }
    }
}
