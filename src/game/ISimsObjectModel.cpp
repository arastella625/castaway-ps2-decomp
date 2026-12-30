#define CTILEPT_DECLARE_ONLY
#include "game/ISimsObjectModel.h"
#include "engine/resource/ERModel.h"
#include "game/EHouse.h"
#include "game/EIWallPart.h"
#include "common/EGlobal.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/manager/EAnimManager.h"
#include "game/animation/WindTree.h"
#include "game/level/ELevelDrawData.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core/AnimTable.h"
#include "game/simulator/core/CTilePt.h"
#include "game/simulator/objectdata/XObjLang.h"

extern u32 _framecount; // 0x49FDB8
extern bool _ISOM_bUpdateWarn; // 0x49ADDC  Wii's names
extern bool _ISOM_bInitWarn;   // 0x49ADE0

// Wii: members of EAnimController, inlined on PS2.
static inline bool IsEnabled(const EAnimController &anim)
{
    return ((int)anim.mFlags >> 1) & 1;
}

// EAnimController::GetNodeCount with the information passed in, so the member's offset folds.
static inline int GetNodeCount(const EAnimController::NodeInfo *info)
{
    return info ? info->GetSize() : 0;
}

// Wii: AnyNodesHidden.
static inline bool AnyNodesHidden(const EAnimController &anim)
{
    return ((int)anim.pad_0x4 >> 3) & 1;
}

static inline EACNodeState *GetNodeStates(const EAnimController &anim)
{
    return anim.mStates.mNodes;
}

// This file calls the copy the game keeps out of line.
inline void AUTOPTR<AnimTable>::Reset()
{
    AnimTable::DestroyInstanceOutOfLine(mObject);
    mObject = 0;
}

static inline bool OutgoingBlendingInProcess(const EAnimController *anim)
{
    for (int i = 0; i <= (int)anim->mFirstOverlayTrack - 1; i++) {
        const EACTrack *track = &anim->mTracks[i];
        if (track->mActive == 1 && (track->mFlags & 0x80000) && track->mIntensity > 0.0f)
            return true;
    }
    return false;
}

// The room on the far side of a door or window's wall, or -1 for an object that isn't one.
s16 ISimsObjectModel::GetAdjacentRoom(bool refresh)
{
    if (refresh)
        mWall = 0;
    if (mObject->IsPortal()) {
        if (!mWall)
            SetWallForPortal();
        if (mWall)
            return mWall->GetAdjacentRoom();
    }
    return -1;
}

void ISimsObjectModel::UpdateAnimController()
{
    mAnimController.Update(0, 0, EVec3(1.0f));
}

void ISimsObjectModel::SafeDelete()
{
    delete this;
}

const ETypeInfo *ISimsObjectModel::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ISimsObjectModel::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ISimsObjectModel::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ISimsObjectModel::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

ISimInstance *ISimsObjectModel::GetShadow()
{
    return mShadow;
}

void ISimsObjectModel::InsertSubModelsInHouse(ERLevel *level)
{
    for (NLIteratorPtrType *it = mSubModels.Head(); it; it = it->mNext)
        level->InsertInstance((ISimInstance *)it->mValue, 0);
}

void ISimsObjectModel::PropigateFlagsToSubModels()
{
    for (NLIteratorPtrType *it = mSubModels.Head(); it; it = it->mNext)
        ((ISimInstance *)it->mValue)->SetCursFlags(mFlags);
}

void ISimsObjectModel::RemoveSubModelsFromHouse(ERLevel *level)
{
    for (NLIteratorPtrType *it = mSubModels.Head(); it; it = it->mNext) {
        ISimInstance *model = (ISimInstance *)it->mValue;
        level->RemoveInstance(model);
        if (model->GetShadow())
            level->RemoveInstance(model->GetShadow());
        if (model->mLights[0])
            level->RemoveLight(model->mLights[0]);
        if (model->mLights[1])
            level->RemoveLight(model->mLights[1]);
    }
}

// The model is its own shadow, when the model file says it casts one.
void ISimsObjectModel::CreateShadow()
{
    mShadow = 0;
    if (mData.mModel && mData.mModel->mMdf.field_0x30) {
        mShadow = this;
        mInstanceFlags |= 0x20000;
        EIStaticModel::mAnimController = &mAnimController;
    }
}

void ISimsObjectModel::SetOutOfWorld()
{
}

void ISimsObjectModel::StartBurp()
{
}

// Word 0x4E of the definition: 0 for an object that isn't a tree, else the tree's type plus 1.
int ISimsObjectModel::GetTreeType()
{
    if (mObject && mObject->GetDef()[0x4e])
        return mObject->GetDef()[0x4e] - 1;
    return 4;
}

bool ISimsObjectModel::IsMultiTilePart()
{
    return (*(u8 **)&mObject->GetDef()[0x60])[9] != 0;
}

void ISimsObjectModel::Create(cXObject *object, EHouse *house)
{
    mObject = object;
    mHouse = house;
    if (object && house) {
        SetObjOrient();
        SetInitalObjectState();
    } else {
        DoAnimation();
    }
    if (mData.mModel)
        Init();
    if (mObject && mObject->GetDef()[0x4e])
        TreeBranchManager::GetManager()->AssignRandomBranches(this);
}

void ISimsWallObjectModel::Create(cXObject *object, EHouse *house)
{
    mObject = object;
    mHouse = house;
    SetInitalObjectState();
    ISimsWallObjectModel::SetObjOrient();
    if (mData.mModel)
        Init();
}

void ISimsMultiTileObjectModel::Create(cXObject *object, EHouse *house)
{
    mObject = object;
    mHouse = house;
    ISimsMultiTileObjectModel::SetObjOrient();
    SetInitalObjectState();
    if (mData.mModel)
        Init();
}

inline void ISimsObjectModel::UpdateBulb(const ObjAnimDef *def)
{
    if (def && mAnimDef.GetLight() != def->mBulbOn) {
        mAnimDef.SetLight(def->mBulbOn);
        mBulb->mEnabled = mAnimDef.GetLight() == 1;
    }
}

void ISimsObjectModel::SetInitalObjectState()
{
    int state = mObject->GetData(0);
    if (mAnimState != state) {
        const ObjAnimDef *def = GetAnimDef(state, _ISOM_bInitWarn);
        mAnimState = state;
        field_0x5c0 = 0;
        UpdateModel(def);
        SetupCharacter();
        InitBulb();
        if (mBulb)
            UpdateBulb(def);
        UpdateParticle(def);
        UpdateAnimTrack(def, false);
        UpdateShader(def);
        DoAnimation();
    }
}

// The definition whose graphic is the object's state; a list that starts with -1 is in order.
const ObjAnimDef *ISimsObjectModel::GetAnimDef(int graphic, bool)
{
    const VECTOR<ObjAnimDef> *defs = *(const VECTOR<ObjAnimDef> **)&mObject->GetDef()[0x60];
    int count = defs ? defs->size() : 0;
    int index = graphic;
    if ((**(VECTOR<ObjAnimDef> **)&mObject->GetDef()[0x60])[0].mGraphic != -1) {
        bool found = false;
        for (int i = 0; i < count; i++) {
            if ((**(VECTOR<ObjAnimDef> **)&mObject->GetDef()[0x60])[i].mGraphic == graphic) {
                found = true;
                index = i;
                break;
            }
        }
        if (!found)
            index = 0;
    }
    if (index < 0 || index >= count)
        index = 0;
    return &(**(VECTOR<ObjAnimDef> **)&mObject->GetDef()[0x60])[index];
}

// Asks for the clip the state needs; true once it is loaded.
long ISimsObjectModel::PreloadAnimation(s16 graphic)
{
    u32 id;
    if (mObject->GetDataOutOfLine(0x38) & 1)
        id = (u32)GetAnimRefByIndex(mObject->GetData(0x23), _ISOM_bUpdateWarn);
    else
        id = GetAnimDef(graphic, _ISOM_bUpdateWarn)->mAnimationID;
    if (mPreloadAnim) {
        if (mPreloadAnim != id) {
            _animman.DelRefAsync(mPreloadAnim, 1);
            mPreloadAnim = 0;
        } else {
            if (!_animman.GetRef(id))
                return false;
            _animman.DelRef(mPreloadAnim, 1);
            mPreloadAnim = 0;
            return true;
        }
    }
    if (!_animman.GetRef(id)) {
        mPreloadAnim = id;
        _animman.AddRefAsync(id);
        return false;
    }
    return true;
}

// How far the Sim using the object has moved it up or down, at most 1 either way.
f32 ISimsObjectModel::GetHeightOffset()
{
    if (mNoHeightOffset)
        return 0.0f;
    cXObject *object = GetObjectModule()->GetObjectFromID(mObject->GetData(2));
    if (object) {
        ESim *sim = (ESim *)object->mESimPerson;
        if (sim) {
            EVec3 pos;
            ((SAnimator *)sim->mPerson->mAnimator)->GetBonePos((SAnimator::BoneIdx)0, pos);
            if (pos.z > 0.001f) {
                if (!(pos.z >= -1.0f))
                    return -1.0f;
                return pos.z <? 1.0f;
            }
        }
    }
    return 0.0f;
}

void ISimsObjectModel::UpdateTracks()
{
    if (mAnimMode == 1) {
        EACTrack *track = mAnimController.GetTrackAnimDef((eTrackFlags)0x20000);
        if (field_0x514 < 0.24f || (track && !track->mBlendType)) {
            mAnimController.Enable(true, mOrient);
            field_0x4f4_0 = 0;
        } else {
            field_0x4f4_0 = 1;
        }
        UpdateAnimController();
        field_0x4f4_0 = 0;
    } else if (mAnimMode == 2) {
        UpdateAnimController();
        if (!OutgoingBlendingInProcess(&mAnimController))
            mAnimMode = 1;
    }
}

inline bool ISimsObjectModel::ShouldPlaceOnWaterSurface()
{
    if (mObject && ((u16)mObject->GetData(0x2a) >> 7) & 1)
        return true;
    return false;
}

// Not when the lot is level, on water, on a slot of height kind 5 with no offset, or held by a Sim.
bool ISimsObjectModel::ShouldPlaceOnTerrain()
{
    bool place = true;
    if (!_globals.mEnableUnevenTerrain)
        return false;
    if (ShouldPlaceOnWaterSurface())
        return false;
    if (mObject) {
        cXObject *container = mObject->GetContainer();
        if (container) {
            ObjectSlot *slot = container->GetObjectSlotOutOfLine(mObject->GetContainedSlotNum());
            if (slot && slot->GetHeight() == 5 && slot->field_0x20 == 0.0f)
                place = false;
            while (container) {
                if (container->GetPerson())
                    place = false;
                container = container->GetContainer();
            }
        }
    }
    return place;
}

inline bool ISimsObjectModel::IsVisible()
{
    if (!mData.mModel)
        return false;
    if (mObject && mObject->GetData(0x22))
        return false;
    return true;
}

int ISimsObjectModel::VisibilityTest(E3DWindow &window)
{
    EBound3 bounds;
    bounds = *GetBounds();
    if (ShouldPlaceOnTerrain()) {
        EVec3 center = bounds.Center();
        f32 height;
        if (ERLevel::FindOuterLotIntersectionDown(center, 1000.0f, height, (RaycastLastHit *)&pad_0x45c[0x30])) {
            bounds.mMin.z += height;
            bounds.mMax.z += height;
        }
    }
    int result = window.Test(bounds);
    if (!(result & 1) && (!IsVisible() || IsHidden()))
        result = 1;
    return result;
}

void ISimsObjectModel::DrawAsShadow(ELevelDrawData &data)
{
    if (mData.mModel && !IsHidden()) {
        if (mAnimMode && mAnimController.GetNodeMatrices() && IsEnabled(mAnimController)) {
            // Wii: ELevelDrawData::AnimController(EAnimController *, int).
            EAnimController *anim = &mAnimController;
            int matsInDLs = mMatsInDLs;
            if (data.mAnimController != anim) {
                data.mModelMatrix = 0;
                data.mAnimController = anim;
                EMat4 *matrices = anim->mNodeMatrices;
                int count = GetNodeCount(mAnimController.mNodeInfo);
                if (matsInDLs)
                    data.mRC->ModelMatrixList(matrices, count);
                else
                    data.mRC->ModelMatrices(matrices, count);
            }
        } else
            data.ModelMatrix(&mMatrix);
        int count = mData.mNumDigests;
        Digest *digest = mData.mDigests;
        while (count) {
            if (!(digest->mFlags & 0x801) && !(digest->field_0x2 & 8)) {
                data.ChangeShaderShadow(digest->mShader);
                data.mRC->DisplayList(digest->mDL);
            }
            count--;
            digest++;
        }
    }
}

void ISimsObjectModel::CalcOrient()
{
    if (mShadow && mShadow != this) {
        EMat4 mat;
        GetOrient(mat);
        mat.PostTranslate(EVec3(0.0f, 0.0f, 0.1f));
        mShadow->SetOrient(mat);
    }
}

void ISimsObjectModel::SetObjOrient()
{
    cXObject *object = mObject;
    f32 x = mHouse->mPos.x;
    f32 y = mHouse->mPos.y;
    CTilePt tile = object->GetCTilePt();
    f32 rotation = object->GetData(1) * 0.78539819f;
    mRotation = rotation;
    ApplyMatrix(rotation, EVec3(tile.GetXOutOfLine() + x, tile.GetYOutOfLine() + y, 0.0f), EVec3(1.0f));
}

void ISimsObjectModel::DoAnimation()
{
    if (GetNodeCount(mAnimController.mNodeInfo)) {
        EMat4 mat(mOrient);
        if (ShouldPlaceOnTerrain()) {
            f32 height;
            if (ERLevel::FindOuterLotIntersectionDown(*(EVec3 *)mat.m[3], 1000.0f, height, (RaycastLastHit *)pad_0x45c)) {
                if (mObject)
                    mObject->SetElevation(height * 16.0f);
                mat.m[3][2] += height;
            }
        }
        mAnimMatrix = mat;
        mAnimController.Compute(mat, _framecount);
        Digest *digest = mData.mDigests;
        int count = mData.mNumDigests;
        if (AnyNodesHidden(mAnimController)) {
            EACNodeState *nodes = GetNodeStates(mAnimController);
            while (count) {
                s16 flags = digest->field_0x2 & ~8;
                s16 node = digest->mSortKey;
                if (node != -1)
                    flags |= *(u16 *)((u8 *)nodes + node * 0x40 + 0x3c) & 8;
                digest->field_0x2 = flags;
                count--;
                digest++;
            }
        } else {
            while (count) {
                digest->field_0x2 &= ~8;
                count--;
                digest++;
            }
        }
    }
    if (mPointLights.GetCount() > 0)
        AnimateLights();
}

// A clip by its place in the object's own list, else in its semi-global one.
AnimRef *ISimsObjectModel::GetAnimRefByIndex(s16 index, bool)
{
    bool hasOwn = false;
    AUTOPTR<AnimTable> own;
    own.CreateInstance();
    if (own->Load(mObject->GetSelector()->GetNamespaceID(), 0x87) != -1)
        hasOwn = true;
    AUTOPTR<AnimTable> semi;
    bool hasSemi = false;
    if (mObject->GetSelector()->GetSemiNamespaceID() != 0xffffffff) {
        semi.CreateInstance();
        if (semi->Load(mObject->GetSelector()->GetSemiNamespaceID(), 0x87) != -1)
            hasSemi = true;
    }
    int count = 0;
    if (hasOwn)
        count = own->GetCount();
    if (hasSemi && semi->GetCount() > count)
        count = semi->GetCount();
    if (index >= count)
        return 0;
    u32 id;
    if (!own->GetEntry(index))
        id = *(const u32 *)semi->GetEntry(index);
    else
        id = *(const u32 *)own->GetEntry(index);
    return (AnimRef *)id;
}
