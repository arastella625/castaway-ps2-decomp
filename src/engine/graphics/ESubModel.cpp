#include "engine/graphics/ESubModel.h"
#include "engine/graphics/ERC.h"
#include "base/core/EFile.h"
#include "engine/resource/ERModel.h"

ESubModel::ESubModel()
{
    field_0x10 = 0;
}

ESubModel::~ESubModel()
{
    field_0x10 = 0;
    ERedBlackTree *trees = &mQuadTrees;
    ERedBlackTreeNode *node = mQuadTrees.mList.Head();
    while (node) {
        ESubModelQuadTree *tree = (ESubModelQuadTree *)node->mValue;
        ERedBlackTreeNode *next = node->mNext;
        delete tree;
        node = next;
    }
    trees->RemoveAll();
}

void ESubModel::DelRefSubResources()
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].DelRefSubResources();
}

void ESubModel::AddRefSubResources()
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].AddRefSubResources();
}

int ESubModel::TryIncrementSubResources()
{
    for (int i = 0; i < mShaders.GetCount(); i++) {
        if (!mShaders[i].TryIncrementSubResources()) {
            for (int j = i - 1; j >= 0; j--)
                mShaders[j].DelRefSubResources();
            return 0;
        }
    }
    return 1;
}

void ESubModel::Draw(ERC *erc)
{
    for (int i = 0; i < mShaders.GetCount(); i++) {
        ESubModelShader &shader = mShaders[i];
        shader.mShader->Select(erc, 0);
        erc->SetMipMap(shader.mMipMapBias, 0);
        erc->DisplayList(shader.mDL);
    }
}

void ESubModel::DrawGeometry(ERC *erc)
{
    for (int i = 0; i < mShaders.GetCount(); i++) {
        ESubModelShader &shader = mShaders[i];
        erc->SetMipMap(shader.mMipMapBias, 0);
        erc->DisplayList(shader.mDL);
    }
}

void ESubModel::DrawAsShadow(ERC *erc)
{
    for (int i = 0; i < mShaders.GetCount(); i++) {
        ESubModelShader &shader = mShaders[i];
        shader.mShader->GetShader()->SelectForShadowMask(erc);
        erc->SetMipMap(shader.mMipMapBias, 0);
        erc->DisplayList(shader.mDL);
    }
}

void ESubModel::DrawWireFrame(ERC *erc)
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].DrawWireFrame(erc);
}

void ESubModel::BuildDisplayList(bool a, const char *name, bool b, f32 c, f32 d)
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].BuildDisplayList(a, name, b, c, d);
}

void ESubModel::BuildDisplayList(ESMBuildDisplayListData *data)
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].BuildDisplayList(data);
}

void ESubModel::GetMinMaxX(f32 *min, f32 *max)
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].GetMinMaxX(min, max);
}

bool ESubModel::BuildDisplayListStripsMorph()
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].BuildDisplayListStripsMorph();
    return true;
}

void ESubModel::ResetStripsMorph()
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].ResetStripsMorph();
}

int ESubModel::ApplyMorphTargetsToStripsMorph(f32 *browseWeights, f32 *userWeights)
{
    int applied = 1;
    for (int i = 0; i < mShaders.GetCount(); i++) {
        bool ok = mShaders[i].ApplyMorphTargetsToStripsMorph(browseWeights, userWeights);
        applied &= ok;
    }
    return applied;
}

void ESubModel::ApplyLatticesToStripsMorph()
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].ApplyLatticesToStripsMorph();
}

void ESubModel::AllocateMorphTargetArray(u32 browseCount, u32 regionCount)
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].AllocateMorphTargetArray(browseCount, regionCount);
}

bool ESubModel::RegisterCurrentBrowseMorphTarget(ESubModel *target, int index)
{
    bool registered = false;
    for (int i = 0; i < mShaders.GetCount(); i++)
        registered = mShaders[i].RegisterCurrentBrowseMorphTarget(&target->mShaders[i], index);
    return registered;
}

void ESubModel::UnregisterCurrentBrowseMorphTarget(int index)
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].UnregisterCurrentBrowseMorphTarget(index);
}

void ESubModel::UnregisterUserSelectedMorphTarget(int index)
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].UnregisterUserSelectedMorphTarget(index);
}

void ESubModel::PromoteCurrentBrowseMorphTarget(int *indices, int region)
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].PromoteCurrentBrowseMorphTarget(indices, region);
}

void ESubModel::CreateLatticeParameterVerts(TArray<BSplineVolume, TArrayERModelAllocator> *lattices)
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].CreateLatticeParameterVerts(lattices);
}

void ESubModel::FreeLatticeResource()
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].FreeLatticeResource();
}

void ESubModel::FreeStripResource()
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].FreeStripResource(false);
}

void ESubModel::FreeMorphStripResource()
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].FreeMorphStripResource();
}

bool ESubModel::HasModifiableColor()
{
    for (int i = 0; i < mShaders.GetCount(); i++) {
        if (mShaders[i].CanColorBeModified())
            return true;
    }
    return false;
}

void ESubModel::TransformModelUV(const EVec2 &a, const EVec2 &b, u32 c, const EVec2 &d, const EVec2 &e,
                                 bool f, bool g)
{
    for (int i = 0; i < mShaders.GetCount(); i++)
        mShaders[i].TransformModelUV(a, b, c, d, e, f, g);
}

#ifdef NON_MATCHING
// Not compared: asm_filter.py refuses the last loop, a short one whose branch GCC leaves outside
// .set noreorder. The game pads it with a nop before the branch.
void ESubModel::CreateQuadTrees()
{
    u32 count = mShaders.GetCount();
    if (count && (mShaders[0].field_0x6c < 0 || mQuadTrees.GetSize() == 0))
        return;
    for (u32 i = 0; i < count; i++) {
        ESubModelShader *shader = &mShaders[i];
        EQuadTree *tree = 0;
        mQuadTrees.Find(shader->mShaderId, (u32 *)&tree);
        tree->SetQuadTreeSMS(shader);
        shader->mIndex = i;
    }
    for (ERedBlackTreeNode *node = mQuadTrees.Head(); node; node = ERedBlackTree::Next(node))
        ((EQuadTree *)ERedBlackTree::GetValue(node))->UpdateActualBoundingBox();
}
#endif

bool ESubModel::RaycastIntersection(const EVec3 &from, const EVec3 &ray, const EVec3 &dir, EVec3 &hit,
                                    f32 &distance, bool any, bool notLast, RaycastLastHit *last)
{
    bool result = false;
    if (last && last->field_0xc != -1 && !notLast) {
        if (mShaders[last->field_0xc].RaycastIntersection(ray, dir, hit, distance, any, false, last))
            return true;
    }
    for (ERedBlackTreeNode *node = mQuadTrees.Head(); node; node = ERedBlackTree::Next(node)) {
        EQuadTree *tree = (EQuadTree *)ERedBlackTree::GetValue(node);
        TArray<ESubModelShader *, TArrayDefaultAllocator> shaders;
        tree->GetSMSListForRayIntersection(from, shaders);
        int count = shaders.GetCount();
        for (int i = 0; i < count; i++) {
            ESubModelShader *shader = shaders[i];
            if (shader->RaycastIntersection(ray, dir, hit, distance, any, true, last)) {
                result = true;
                if (last)
                    last->field_0xc = shader->mIndex;
                if (any)
                    return true;
                break;
            }
        }
    }
    return result;
}

void ESubModel::Read(EFile *file, int version)
{
    file->Read(&field_0xc, 4);
    if (version >= 0x43) {
        u32 numTrees;
        file->Read(&numTrees, 4);
        for (u32 i = 0; i < numTrees; i++) {
            u32 id;
            EVec3 min;
            EVec3 max;
            file->Read(&id, 4);
            file->Read(&min, 12);
            file->Read(&max, 12);
            EQuadTree *tree = new EQuadTree(min, max);
            mQuadTrees.Insert(id, (u32)tree, false);
        }
    }
    int numShaders;
    file->Read(&numShaders, 4);
    mShaders.SetSize(0, 0);
    mShaders.SetSize(numShaders, 0);
    for (int i = 0; i < numShaders; i++) {
        if (field_0x10 && field_0x10->GetNumLattices())
            mShaders[i].field_0x4 = 1;
        mShaders[i].field_0x20 = (EResource *)this;
        mShaders[i].Read(file, version);
    }
}
