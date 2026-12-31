#include "engine/resource/ERModel.h"
#include "base/core/EAllocGroup.h"
#include "base/core/EFloatTree.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "common/EVec3Length.h"
#include "common/EVec4.h"
#include "common/EVecMath.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EACNodeState.h"
#include "engine/graphics/ERC.h"
#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "engine/resource/EResourceRefInline.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERModel::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERModel::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERModel::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERModel::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERModel::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}
void ERModel::Refresh(EFile *file)
{
    if (file) {
        LoadModel(file);
    }
}

void *ERModel::operator new(unsigned int size)
{
    return _modelman.Alloc(size, 8);
}

void *ERModel::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERModel::New()
{
    return new ERModel;
}

void ERModel::Construct(ERModel *object)
{
    new (object) ERModel;
}

void ERModel::Destruct(ERModel *object)
{
    object->ERModel::~ERModel();
}

ERModel::ERModel()
    : mBound(0.0f), mBoundSphere(0.0f), field_0x80(0.0f), mScale(1.0f), field_0x9c(0), mBrowseTargets(0), mBrowseWeights(0),
      mNumBrowseTargets(0), mUserTargets(0), mUserWeights(0), mNumUserTargets(0), field_0xc4(0),
      field_0xf8(0), field_0xf9(-1), field_0xfc(0), field_0x100(0), field_0x104(0)
{
    mScaleMatrix = 0;
    field_0x13c = 0;
    mUVTransformed = false;
    mMorphDirty = true;
    mBound.mMin = mBound.mMax = EVec3(0.0f);
    field_0x80.mMin = field_0x80.mMax = EVec3(0.0f);
    memset(field_0x108, 0, sizeof(field_0x108));
}

ERModel::~ERModel()
{
    DeallocateScaleMatrix();
    if (field_0x100) {
        _modelman.Free(field_0x100);
        field_0x100 = 0;
    }
    field_0xf8 = 0;
    field_0xfc = 0;
    field_0xf9 = -1;
    FreeMorphTargetArrays();
}

// ResourceTArray.cpp has these.
void CopyTArray(TArray<BSplineVolume, TArrayERModelAllocator> &array, EFile *file);
void CopyTArray(TArray<ENCamera, TArrayERModelAllocator> &array, EFile *file);
void CopyTArray(TArray<ENDummy, TArrayERModelAllocator> &array, EFile *file);
void CopyTArray(TArray<SimsLightInfo, TArrayERModelAllocator> &array, EFile *file);
template <> void TArray<ESubModel, TArrayERModelAllocator>::SetSize(int count, int capacity); // 0x44D7E0

// A flag is one byte in the file.
template <class T> static inline void ReadFlag(EFile *file, T &flag)
{
    u8 byte;
    file->Read(&byte, 1);
    flag = byte != 0;
}

void ERModel::LoadFromFile(EFile *file)
{
    if (file) {
        EDataHeader header;
        if (!header.Read(*file, 'MODL', 0x39, 0x45))
            return;
        header.GetName();
        field_0x10_a = header.field_0x10;
        DeallocateScaleMatrix();
        field_0x13c = 0;
        file->Read(&field_0x104, 4);
        file->Read(field_0x108, sizeof(field_0x108));
        file->Read(&field_0xf8, 1);
        file->Read(&field_0xfc, 4);
        if (field_0x100) {
            _modelman.Free(field_0x100);
            field_0x100 = 0;
        }
        if (field_0xfc) {
            field_0x100 = _modelman.Alloc(field_0xfc * sizeof(EMat4), 16);
            file->Read(field_0x100, field_0xfc * sizeof(EMat4));
        }
        CopyTArray(mLattices, file);
        CopyTArray(mDummies, file);
        CopyTArray(mCameras, file);
        CopyTArray(mLights, file);
        ReadFlag(file, mMdf.field_0x8);
        file->Read(&mScale, 4);
        int count;
        file->Read(&count, 4);
        mSubModels.SetSize(0, 0);
        mSubModels.SetSize(count, 0);
        for (int i = 0; i < count; i++) {
            mSubModels[i].field_0x10 = this;
            mSubModels[i].Read(file, header.field_0x4);
        }
        file->Read(&mBoundSphere, sizeof(mBoundSphere));
        file->Read(&mBound, sizeof(mBound));
        file->Read(&field_0x80, sizeof(field_0x80));
        file->Read(&field_0x13c, 1);
        ReadFlag(file, field_0x9c);
        ReadFlag(file, mMdf.field_0x4);
        ReadFlag(file, mMdf.field_0x8);
        if (header.field_0x4 >= 0x45) {
            ReadFlag(file, mMdf.field_0x2c);
            ReadFlag(file, mMdf.field_0x30);
            ReadFlag(file, mMdf.field_0x34);
        }
        FinishLoad(field_0x13c);
    }
}

// 6 of 8 words differ: the game has a frame of 0x40 with the return address at 0x30, and a nop
// after the call, as if something inlined here had locals that are never used. The logic is
// complete.
#ifdef NON_MATCHING
void ERModel::LoadModel(EFile *file)
{
    if (file)
        LoadFromFile(file);
}
#endif

// Unpacks the flags the file ends with and builds what is not stored.
void ERModel::FinishLoad(char flags)
{
    mMdf.field_0x0 = (flags & 0x01) != 0;
    mMdf.field_0xc = (flags & 0x02) != 0;
    mMdf.field_0x10 = (flags & 0x04) != 0;
    mMdf.field_0x1c = (flags & 0x08) != 0;
    mMdf.field_0x24 = (flags & 0x10) != 0;
    mMdf.field_0x20 = (flags & 0x20) != 0;
    mMdf.field_0x14 = (flags & 0x40) != 0;
    mMdf.field_0x18 = (flags & 0x80) != 0;
    f32 min = 1e8f;
    f32 max = -1e8f;
    if (mMdf.field_0x1c) {
        for (int i = 0; i < mSubModels.GetCount(); i++)
            mSubModels[i].GetMinMaxX(&min, &max);
    }
    for (int j = 0; j < mSubModels.GetCount(); j++)
        mSubModels[j].CreateQuadTrees();
    if (mMdf.field_0x20)
        CreateLatticeParameterVerts();
    if (!mMdf.field_0x24) {
        ESMBuildDisplayListData data;
        data.mName = "N/A";
        data.mMdf = &mMdf;
        data.mMinX = min;
        data.mMaxX = max;
        data.mBlends = false;
        for (int k = 0; k < mSubModels.GetCount(); k++)
            mSubModels[k].BuildDisplayList(&data);
        field_0xc4 = data.mBlends;
    }
}

void ERModel::CalcOrientedBoundSphere(const EMat4 &matrix, EBoundSphere &out)
{
    f32 scale = matrix.GetMaxScale();
    out.mCenter = matrix * mBoundSphere.mCenter;
    out.mRadius = mBoundSphere.mRadius * scale;
}

void ERModel::DelRefSubResources()
{
    for (int i = 0; i < mSubModels.GetCount(); i++)
        mSubModels[i].DelRefSubResources();
}

void ERModel::AddRefSubResources()
{
    for (int i = 0; i < mSubModels.GetCount(); i++)
        mSubModels[i].AddRefSubResources();
}

int ERModel::TryIncrementSubResources()
{
    for (int i = 0; i < mSubModels.GetCount(); i++) {
        if (!mSubModels[i].TryIncrementSubResources()) {
            for (i--; i >= 0; i--)
                mSubModels[i].DelRefSubResources();
            return 0;
        }
    }
    return 1;
}

int ERModel::GetShaderCount()
{
    int count = 0;
    for (int i = 0; i < mSubModels.mCount; i++)
        count += mSubModels[i].mShaders.mCount;
    return count;
}

EMat4 *ERModel::GetScaleMatrix()
{
    if (!mScaleMatrix) {
        mScaleMatrix = (EMat4 *)_modelman.Alloc(sizeof(EMat4), 16);
        if (mScale != 0.0f)
            mScaleMatrix->Scale(EVec3(mScale));
        else
            mScaleMatrix->Id();
    }
    return mScaleMatrix;
}

void ERModel::DeallocateScaleMatrix()
{
    if (mScaleMatrix) {
        _modelman.Free(mScaleMatrix);
        mScaleMatrix = 0;
    }
}

void ERModel::DrawGeometry(ERC *erc)
{
    for (int i = 0; i < mSubModels.GetCount(); i++)
        mSubModels[i].DrawGeometry(erc);
}

void ERModel::DrawAsShadow(ERC *erc)
{
    for (int i = 0; i < mSubModels.GetCount(); i++)
        mSubModels[i].DrawAsShadow(erc);
}

void ERModel::Draw(ERC *erc)
{
    for (int i = 0; i < mSubModels.GetCount(); i++)
        mSubModels[i].Draw(erc);
}

static inline void AddPart(EFloatTree &tree, f32 distance, ESubModel *part)
{
    tree.Insert(distance, (u32)part, true);
}

struct ViewPlane : public EVec4 {
    ViewPlane(const EVec3 &point, const EVec3 &direction)
{
    EVec3 &normal = *(EVec3 *)this;
    normal = direction;
    ::Normalize(normal);
    w = 1.0f;
    w = -Dot(point, normal);
}
    f32 Distance(const EVec3 &point) const
    {
        return Dot(*(const EVec3 *)this, point) + w;
    }
};

// Draws the parts that hang from the skeleton's nodes. A translucent model's parts go in order of
// their distance along the view; a part of no node is drawn at once.
void ERModel::DrawHierarchical(ERC *erc, EMat4 *matrices, EACNodeState *states, int count)
{
    if (!count || !matrices)
        return;
    if (field_0x9c)
        erc->ModelMatrixList(matrices, count);
    else
        erc->ModelMatrices(matrices, count);
    E3DWindow *window = (E3DWindow *)EWindow::m_pCurrent3DWindow;
    if (mMdf.field_0x8 && window) {
        ViewPlane plane(window->mPosition, window->mDirection);
        EFloatTree tree;
        for (int i = 0; i < mSubModels.GetCount(); i++) {
            ESubModel &part = mSubModels[i];
            int node = part.field_0xc;
            if (node >= 0) {
                if (!(states[node].mFlags & 8)) {
                    AddPart(tree, plane.Distance((const EVec3 &)matrices[node][3]), &part);
                }
            } else {
                part.Draw(erc);
            }
        }
        for (EFloatTreeNode *node = tree.mList.mTail; node; node = node->mLast)
            ((ESubModel *)node->mValue)->Draw(erc);
    } else {
        for (int i = 0; i < mSubModels.GetCount(); i++) {
            ESubModel &part = mSubModels[i];
            int node = part.field_0xc;
            if (node < 0 || !(states[node].mFlags & 8))
                part.Draw(erc);
        }
    }
}

void ERModel::RebuildAfterWelding()
{
    if (this && mMdf.field_0xc) {
        for (int i = 0; i < mSubModels.GetCount(); i++)
            mSubModels[i].BuildDisplayList(mMdf.field_0xc, "N/A", false, 0.0f, 0.0f);
        mMorphDirty = true;
    }
}

bool ERModel::RegisterCurrentBrowseMorphTarget(ERModel *target, int index)
{
    if (index < 0 || index > mNumBrowseTargets)
        return false;
    if (mSubModels.GetCount() != target->mSubModels.mCount)
        return false;
    if (mBrowseTargets[index] && mBrowseTargets[index] != target) {
        UnregisterCurrentBrowseMorphTarget(mBrowseTargets[index]);
        mBrowseTargets[index] = 0;
        mBrowseWeights[index] = 0.0f;
    }
    if (!mBrowseTargets[index]) {
        mBrowseTargets[index] = target;
        for (int i = 0; i < mSubModels.GetCount(); i++)
            mSubModels[i].RegisterCurrentBrowseMorphTarget(&target->mSubModels[i], index);
        mBrowseWeights[index] = 0.0f;
    }
    return true;
}

ERModel *ERModel::RegisterCurrentBrowseMorphTarget(u32 id, int index)
{
    ERModel *target = (ERModel *)_modelman.AddRef(id, 0, 0);
    if (target) {
        if (RegisterCurrentBrowseMorphTarget(target, index))
            return target;
        target->DelRef();
        return 0;
    }
    return 0;
}

void ERModel::UnregisterAllMorphTargets()
{
    for (int i = 0; i < mNumBrowseTargets; i++)
        UnregisterCurrentBrowseMorphTarget(i);
    for (int j = 0; j < mNumUserTargets; j++)
        UnregisterUserSelectedMorphTarget(j);
}

void ERModel::UnregisterCurrentBrowseMorphTargets()
{
    if (mNumBrowseTargets) {
        for (int i = 0; i < mNumBrowseTargets; i++) {
            if (mBrowseTargets[i])
                UnregisterCurrentBrowseMorphTarget(i);
        }
    }
}

void ERModel::UnregisterCurrentBrowseMorphTarget(int index)
{
    if (mNumBrowseTargets) {
        if (mBrowseTargets[index] && mBrowseTargets[index]->GetRefCount() > 0) {
            mBrowseTargets[index]->DelRef();
            mBrowseTargets[index] = 0;
            mBrowseWeights[index] = 0.0f;
            for (int i = 0; i < mSubModels.GetCount(); i++)
                mSubModels[i].UnregisterCurrentBrowseMorphTarget(index);
        }
    }
}

void ERModel::UnregisterCurrentBrowseMorphTarget(ERModel *target)
{
    if (target && mNumBrowseTargets) {
        bool found = false;
        int i;
        for (i = 0; i < mNumBrowseTargets; i++) {
            if (target == mBrowseTargets[i]) {
                found = true;
                break;
            }
        }
        if (found)
            UnregisterCurrentBrowseMorphTarget(i);
    }
}

void ERModel::CopyWeightsFromUserSelectedToCurrentBrowse(int region)
{
    if (mNumUserTargets) {
        for (int i = 0; i < 2; i++) {
            int index = region * 2 + i;
            ERModel *user = mUserTargets[index];
            if (user) {
                for (int j = 0; j < mNumBrowseTargets; j++) {
                    ERModel *browse = mBrowseTargets[j];
                    if (browse && user->field_0x8 == browse->field_0x8)
                        mBrowseWeights[j] = mUserWeights[index];
                }
            }
        }
    }
}

void ERModel::UnregisterUserSelectedMorphTargetInRegion(int region)
{
    for (int i = 0; i < 2; i++)
        UnregisterUserSelectedMorphTarget(region * 2 + i);
}

void ERModel::UnregisterUserSelectedMorphTarget(int index)
{
    if (mNumUserTargets) {
        if (mUserTargets[index] && mUserTargets[index]->GetRefCount() > 0) {
            mUserTargets[index]->DelRef();
            mUserTargets[index] = 0;
            mUserWeights[index] = 0.0f;
            for (int i = 0; i < mSubModels.GetCount(); i++)
                mSubModels[i].UnregisterUserSelectedMorphTarget(index);
        }
    }
}

#ifdef NON_MATCHING
// 7 of 101 words differ: two registers swapped, the count of indices and the loop counter beside it.
// Tried: both declared first, a pointer into indices, a separate index local, the count unsigned.
// Moves the first two browse targets that have a weight to a region's free places.
void ERModel::PromoteCurrentBrowseMorphTarget(int region)
{
    if (mNumBrowseTargets) {
        int indices[2];
        int i;
        for (i = 0; i < 2; i++)
            indices[i] = -1;
        int count = 0;
        for (int j = 0; j < mNumBrowseTargets; j++) {
            if (mBrowseWeights[j] > 0.0f && count < 2) {
                indices[count] = j;
                count++;
            }
        }
        if (count) {
            for (i = 0; i < 2; i++) {
                int index = indices[i];
                if (index != -1 && mBrowseTargets[index] && !mUserTargets[region * 2 + i]) {
                    mUserTargets[region * 2 + i] = mBrowseTargets[index];
                    mUserWeights[region * 2 + i] = mBrowseWeights[index];
                    mBrowseTargets[index] = 0;
                    mBrowseWeights[index] = 0.0f;
                }
            }
            for (i = 0; i < mSubModels.GetCount(); i++)
                mSubModels[i].PromoteCurrentBrowseMorphTarget(indices, region);
        }
    }
}
#endif

#ifdef NON_MATCHING
// Not compared: asm_filter.py refuses the branch back to the first "return false", which it takes for a
// short loop outside .set noreorder. The game pads it as one too.
// BUG: lets index == mNumBrowseTargets through, as the check in RegisterCurrentBrowseMorphTarget does.
bool ERModel::SetCurrentBrowseMorphTargetWeight(int index, f32 weight, f32 scale)
{
    if (mNumBrowseTargets == 0)
        return false;
    if (index < 0 || index > mNumBrowseTargets)
        return false;
    if (mBrowseTargets[index]) {
        weight = scale * weight;
        if (mBrowseWeights[index] != weight) {
            mBrowseWeights[index] = weight;
            mMorphDirty = true;
        }
    }
    return true;
}
#endif

void ERModel::ClearCurrentBrowseMorphTargetWeights()
{
    if (mNumBrowseTargets) {
        for (int i = 0; i < mNumBrowseTargets; i++)
            mBrowseWeights[i] = 0.0f;
        mMorphDirty = true;
    }
}

void ERModel::ResetStripsMorph()
{
    if (mMorphDirty) {
        for (int i = 0; i < mSubModels.GetCount(); i++)
            mSubModels[i].ResetStripsMorph();
    }
}

int ERModel::ApplyMorphTargetsToStripsMorph()
{
    int applied = 1;
    if (mMorphDirty && mBrowseWeights && mUserWeights) {
        for (int i = 0; i < mSubModels.GetCount(); i++) {
            bool ok = mSubModels[i].ApplyMorphTargetsToStripsMorph(mBrowseWeights, mUserWeights);
            applied &= ok;
            if (!applied)
                return 0;
        }
    }
    return applied;
}

void ERModel::ApplyLatticesToStripsMorph()
{
    if (mMorphDirty) {
        for (int i = 0; i < mLattices.GetCount(); i++)
            mLattices[i].BlendVolumes();
        for (int j = 0; j < mSubModels.GetCount(); j++)
            mSubModels[j].ApplyLatticesToStripsMorph();
    }
}

void ERModel::BuildDisplayListStripsMorph()
{
    if (mMorphDirty) {
        for (int i = 0; i < mSubModels.GetCount(); i++)
            mSubModels[i].BuildDisplayListStripsMorph();
        mMorphDirty = false;
    }
}

void ERModel::CleanMorphTargets(bool keepStrips)
{
    CleanMorphTargetsInline(keepStrips);
}

void ERModel::FreeAllMorphTargetAndLatticeResource(bool keepStrips)
{
    CleanMorphTargetsInline(keepStrips);
    mLattices.FreeAll();
    FreeLatticeResource();
}

void ERModel::FreeStripResource()
{
    for (int i = 0; i < mSubModels.GetCount(); i++)
        mSubModels[i].FreeStripResource();
}

void ERModel::FreeMorphStripResource()
{
    for (int i = 0; i < mSubModels.GetCount(); i++)
        mSubModels[i].FreeMorphStripResource();
}

void ERModel::SetLatticeWeight(int lattice, int keyframe, f32 weight)
{
    if (mLattices[lattice].SetWeight(keyframe, weight))
        mMorphDirty = true;
}

int ERModel::GetNumLatticeKeyframes(int lattice)
{
    return mLattices[lattice].GetNumKeyframes();
}

int ERModel::GetNumLattices()
{
    return mLattices.mCount;
}

void ERModel::CreateLatticeParameterVerts()
{
    for (int i = 0; i < mSubModels.GetCount(); i++)
        mSubModels[i].CreateLatticeParameterVerts(&mLattices);
}

void ERModel::FreeLatticeResource()
{
    for (int i = 0; i < mSubModels.GetCount(); i++)
        mSubModels[i].FreeLatticeResource();
}

bool ERModel::HasModifiableColor()
{
    for (int i = 0; i < mSubModels.GetCount(); i++) {
        if (mSubModels[i].HasModifiableColor())
            return true;
    }
    return false;
}

void ERModel::TransformModelUV(const EVec2 &a, const EVec2 &b, u32 c, const EVec2 &d, const EVec2 &e, bool f)
{
    if (!mUVTransformed) {
        mUVTransformed = true;
        for (int i = 0; i < mSubModels.GetCount(); i++)
            mSubModels[i].TransformModelUV(a, b, c, d, e, mMdf.field_0xc, f);
    }
}

// Parked: 29 of 929 words differ, and every instruction is the same: three addresses (the group, the
// trees and their end) get the last spill slots where the game gives them the first, and one store of
// `this` moves with them. Tried: the counters declared at six places, shared between the passes or not.
#ifdef NON_MATCHING
// Wii: EWeldVert, one vertex in the trees below. The field names are ours.
struct EWeldVert {
    void *mPosition; // 0x0  in the strip, in either of its forms
    s8 *mNormal;     // 0x4
    bool mWelded;    // 0x8
};

// A position in either form, read and written. Inlined on both; names ours.
static inline void GetPosition(EVec3 &out, const EWeldVert *vert, u32 packed)
{
    if (packed) {
        out.Set((f32)((const s16 *)vert->mPosition)[0], (f32)((const s16 *)vert->mPosition)[1],
                (f32)((const s16 *)vert->mPosition)[2]);
    } else {
        const f32 *from = (const f32 *)vert->mPosition;
        out.x = from[0];
        out.y = from[1];
        out.z = from[2];
    }
}

static inline void SetPosition(EWeldVert *vert, const EVec3 &value, u32 packed)
{
    if (packed) {
        s16 *to = (s16 *)vert->mPosition;
        for (int i = 0; i < 3; i++) {
            f32 part = value[i];
            if (part < 0.0f)
                part += -0.5f;
            else
                part += 0.5f;
            to[i] = (s16)(int)part;
        }
    } else {
        *(EVec3 *)vert->mPosition = value;
    }
}

static inline bool IsCloser(const EVec3 &a, const EVec3 &b, f32 square)
{
    return (a - b).MagSq() < square;
}

// Wii: TFloatTree, a tree whose values are pointers to one type.
template <class T> class TFloatTree : public EFloatTree {
public:
    static T GetValue(EFloatTreeNode *node) { return (T)node->mValue; }
    EFloatTreeNode *Insert(f32 key, T value, bool allowDuplicate)
    {
        return EFloatTree::Insert(key, (u32)value, allowDuplicate);
    }
    void Remove(EFloatTreeNode *node) { EFloatTree::Remove(node); }
};

// Moves the vertices of two models that lie within a distance of each other to their middle, so no
// gap shows where the models meet. Both take the first model's normal.
void ERModel::WeldSharedVerts(ERModel *other, f32 distance)
{
    if (!this || !other)
        return;
    if (!IsWeldable() || !other->IsWeldable())
        return;
    distance =
        distance / mScale;
    ERModel *models[2] = { this, other };
    f32 square = distance * distance;
    u32 packed = mMdf.field_0x4;
    int axis = 0;
    f32 longest = 0.0f;
    const EBound3 &bound = mBound;
    for (int i = 0; i < 3; i++) {
        f32 size = bound.mMax[i] - bound.mMin[i];
        if (i == 0 || size > longest) {
            axis = i;
            longest = size;
        }
    }

    // Both models' vertices, in order along the longest side.
    EAllocGroup group(0x1000);
    int i;
    TFloatTree<EWeldVert *> trees[2];
    for (int m = 0; m < 2; m++) {
        for (i = 0; i < models[m]->mSubModels.GetCount(); i++) {
            ESubModel &part = models[m]->mSubModels[i];
            for (int j = 0; j < part.mShaders.GetCount(); j++) {
                ESubModelShader &shader = part.mShaders[j];
                for (int k = 0; k < shader.mStrips.GetCount(); k++) {
                    ESMSStrip &strip = shader.mStrips[k];
                    for (u32 v = 0; v < strip.mVertexCount; v++) {
                        EWeldVert *vert = (EWeldVert *)group.Alloc(sizeof(EWeldVert), 16);
                        f32 key;
                        if (packed) {
                            vert->mPosition = (s16 *)strip.mPositions + v * 4;
                            key = ((s16 *)vert->mPosition)[axis];
                        } else {
                            vert->mPosition = (f32 *)strip.mPositions + v * 4;
                            key = ((f32 *)vert->mPosition)[axis];
                        }
                        if (strip.field_0x8)
                            vert->mNormal = (s8 *)strip.field_0x8 + v * 4;
                        else
                            vert->mNormal = 0;
                        vert->mWelded = false;
                        trees[m].Insert(key, vert, true);
                    }
                }
            }
        }
    }

    for (i = 0; i < models[1]->mSubModels.GetCount(); i++) {
        ESubModel &part = models[1]->mSubModels[i];
        for (int j = 0; j < part.mShaders.GetCount(); j++) {
            ESubModelShader &shader = part.mShaders[j];
            for (int k = 0; k < shader.mStrips.GetCount(); k++) {
                ESMSStrip &strip = shader.mStrips[k];
                for (u32 v = 0; v < strip.mVertexCount; v++) {
                    EVec3 position;
                    if (packed) {
                        for (int n = 0; n < 3; n++)
                            position[n] = ((s16 *)strip.mPositions)[v * 4 + n];
                    } else {
                        position = *(EVec3 *)((f32 *)strip.mPositions + v * 4);
                    }
                    f32 key = position[axis];
                    EVec3 sums[2];
                    EVec3 normals[2];
                    int counts[2];
                    EFloatTreeNode *starts[2];
                    int t;
                    // An entry at the vertex itself is where the search starts, both ways.
                    for (t = 0; t < 2; t++) {
                        sums[t] = EVec3(0.0f);
                        normals[t] = EVec3(0.0f);
                        counts[t] = 0;
                        starts[t] = trees[t].Insert(key, 0, true);
                        for (EFloatTreeNode *node = starts[t]->mLast; node; node = node->mLast) {
                            if (key - node->mKey > distance)
                                break;
                            EWeldVert *vert = (EWeldVert *)node->mValue;
                            if (!vert->mWelded) {
                                EVec3 near;
                                GetPosition(near, vert, mMdf.field_0x4);
                                if ((near - position).MagSq() < square) {
                                    sums[t] += near;
                                    if (vert->mNormal) {
                                        EVec3 normal;
                                        normal.FromS8s(vert->mNormal);
                                        normals[t] += normal;
                                    }
                                    counts[t]++;
                                }
                            }
                        }
                        for (EFloatTreeNode *node = starts[t]->mNext; node; node = node->mNext) {
                            if (node->mKey - key > distance)
                                break;
                            EWeldVert *vert = (EWeldVert *)node->mValue;
                            if (!vert->mWelded) {
                                EVec3 near;
                                GetPosition(near, vert, mMdf.field_0x4);
                                if ((near - position).MagSq() < square) {
                                    sums[t] += near;
                                    if (vert->mNormal) {
                                        EVec3 normal;
                                        normal.FromS8s(vert->mNormal);
                                        normals[t] += normal;
                                    }
                                    counts[t]++;
                                }
                            }
                        }
                        if (counts[0] == 0)
                            break;
                    }
                    if (counts[0] > 0 && counts[1] > 0) {
                        f32 first =
                            1.0f / counts[0];
                        f32 second =
                            1.0f / counts[1];
                        EVec3 middle = (sums[0] * first + sums[1] * second) * 0.5f;
                        EVec3 normal = normals[0] * first;
                        Normalize(normal);
                        for (t = 0; t < 2; t++) {
                            for (EFloatTreeNode *node = starts[t]->mLast; node; node = node->mLast) {
                                if (key - node->mKey > distance)
                                    break;
                                EWeldVert *vert = (EWeldVert *)node->mValue;
                                if (!vert->mWelded) {
                                    EVec3 near;
                                    GetPosition(near, vert, mMdf.field_0x4);
                                    if ((near - position).MagSq() < square) {
                                        SetPosition(vert, middle, mMdf.field_0x4);
                                        if (vert->mNormal)
                                            normal.ToS8s(vert->mNormal);
                                        vert->mWelded = true;
                                    }
                                }
                            }
                            for (EFloatTreeNode *node = starts[t]->mNext; node; node = node->mNext) {
                                if (node->mKey - key > distance)
                                    break;
                                EWeldVert *vert = (EWeldVert *)node->mValue;
                                if (!vert->mWelded) {
                                    EVec3 near;
                                    GetPosition(near, vert, mMdf.field_0x4);
                                    if ((near - position).MagSq() < square) {
                                        SetPosition(vert, middle, mMdf.field_0x4);
                                        if (vert->mNormal)
                                            normal.ToS8s(vert->mNormal);
                                        vert->mWelded = true;
                                    }
                                }
                            }
                        }
                    }
                    if (counts[0])
                        trees[1].Remove(starts[1]);
                    trees[0].Remove(starts[0]);
                }
            }
        }
    }
}
#endif
