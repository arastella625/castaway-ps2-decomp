#include "engine/graphics/EQuadTree.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/ESubModel.h"

#define FLT_MAX 3.40282347e+38F

// Whether the box holds the point, seen from above. Our name.
static inline bool Contains(const EBound3 &box, const EVec3 &point)
{
    return box.mMin.x <= point.x && point.x <= box.mMax.x && box.mMin.y <= point.y && point.y <= box.mMax.y;
}

// Cuts the box down to one of its quarters. Our name.
static inline void TakeQuarter(EVec3 &min, EVec3 &max, EQuadTree::eQuadrants quadrant)
{
    switch (quadrant) {
    case EQuadTree::QUADRANT_0:
        min.y = (min.y + max.y) * 0.5f;
        max.x = (min.x + max.x) * 0.5f;
        break;
    case EQuadTree::QUADRANT_1:
        min.y = (min.y + max.y) * 0.5f;
        min.x = (min.x + max.x) * 0.5f;
        break;
    case EQuadTree::QUADRANT_2:
        max.y = (min.y + max.y) * 0.5f;
        min.x = (min.x + max.x) * 0.5f;
        break;
    case EQuadTree::QUADRANT_3:
        max.y = (min.y + max.y) * 0.5f;
        max.x = (min.x + max.x) * 0.5f;
        break;
    }
}

EQuadTree::EQuadTree(EQuadTree *parent, eQuadrants quadrant) : mBox(0.0f), mActualBox(0.0f)
{
    mShader = 0;
    mParent = parent;
    for (u32 i = 0; i < 4; i++)
        mChildren[i] = 0;
    mDepth = parent->mDepth + 1;
    mQuadrant = quadrant;
    SetupBoundingBoxFromParent(quadrant);
    mActualBox.mMin = EVec3(FLT_MAX);
    mActualBox.mMax = EVec3(-FLT_MAX);
}

EQuadTree::EQuadTree(const EVec3 &min, const EVec3 &max) : mBox(0.0f), mActualBox(0.0f)
{
    mShader = 0;
    mParent = 0;
    mDepth = 0;
    mQuadrant = QUADRANT_0;
    for (u32 i = 0; i < 4; i++)
        mChildren[i] = 0;
    mBox.mMin = min;
    mBox.mMax = max;
    mActualBox.mMin = EVec3(FLT_MAX);
    mActualBox.mMax = EVec3(-FLT_MAX);
}

EQuadTree::~EQuadTree()
{
    for (u32 i = 0; i < 4; i++) {
        delete mChildren[i];
        mChildren[i] = 0;
    }
    mParent = 0;
}

EBound3 EQuadTree::GetChildBoundingBox(eQuadrants quadrant)
{
    EVec3 min;
    EVec3 max;
    min = mBox.mMin;
    max = mBox.mMax;
    TakeQuarter(min, max, quadrant);
    EBound3 box;
    box.mMin = min;
    box.mMax = max;
    return box;
}

void EQuadTree::SetupBoundingBoxFromParent(eQuadrants quadrant)
{
    EVec3 min;
    EVec3 max;
    min = mParent->mBox.mMin;
    max = mParent->mBox.mMax;
    TakeQuarter(min, max, quadrant);
    mBox.mMin = min;
    mBox.mMax = max;
}

void EQuadTree::SetQuadTreeSMS(ESubModelShader *shader)
{
    u32 depth = shader->field_0x68;
    EVec3 min(shader->field_0x50);
    EVec3 max(shader->field_0x5c);
    EBound3 box;
    box.mMin = min;
    box.mMax = max;
    if (depth == 0) {
        mShader = shader;
        SetActualBoundingBoxFromSMS();
    } else {
        EQuadTree *parent = ComputeParentForSMS(box, depth - 1);
        parent->mChildren[shader->field_0x6c] = new EQuadTree(parent, (eQuadrants)shader->field_0x6c);
        parent->mChildren[shader->field_0x6c]->mShader = shader;
        parent->mChildren[shader->field_0x6c]->SetActualBoundingBoxFromSMS();
    }
}

void EQuadTree::SetActualBoundingBoxFromSMS()
{
    EVec3 center = mBox.Center();
    mActualBox.mMin = center;
    mActualBox.mMax = center;
    f32 halfWidth = (mBox.mMax.x - mBox.mMin.x) * mShader->field_0x70 * 0.5f;
    f32 halfHeight = (mBox.mMax.y - mBox.mMin.y) * mShader->field_0x74 * 0.5f;
    mActualBox.mMin.x += mShader->field_0x78.x;
    mActualBox.mMax.x += mShader->field_0x78.x;
    mActualBox.mMin.y += mShader->field_0x78.y;
    mActualBox.mMax.y += mShader->field_0x78.y;
    mActualBox.mMin.x -= halfWidth;
    mActualBox.mMin.y -= halfHeight;
    mActualBox.mMax.x += halfWidth;
    mActualBox.mMax.y += halfHeight;
    mActualBox.mMin.z = -kActualBBZHeight;
    mActualBox.mMax.z = kActualBBZHeight;
}

EQuadTree *EQuadTree::ComputeParentForSMS(EBound3 &box, u32 depth)
{
    if (mDepth == depth)
        return Contains(mBox, box.Center()) ? this : 0;
    if (mDepth < depth) {
        for (u32 i = 0; i < 4; i++) {
            if (Contains(mBox, box.Center())) {
                if (!mChildren[i]) {
                    EBound3 child = GetChildBoundingBox((eQuadrants)i);
                    if (Contains(child, box.Center()))
                        mChildren[i] = new EQuadTree(this, (eQuadrants)i);
                    else
                        continue;
                }
                EQuadTree *parent = mChildren[i]->ComputeParentForSMS(box, depth);
                if (parent)
                    return parent;
            }
        }
    }
    return 0;
}

void EQuadTree::GetSMSListForRayIntersection(EVec3 from, TArray<ESubModelShader *, TArrayDefaultAllocator> &list)
{
    if (mShader) {
        if (ActualBoxContains(from))
            list.Add(mShader);
    } else if (ActualBoxContains(from)) {
        for (u32 i = 0; i < 4; i++) {
            if (mChildren[i])
                mChildren[i]->GetSMSListForRayIntersection(from, list);
        }
    }
}

void EQuadTree::UpdateActualBoundingBox()
{
    if (!mShader) {
        for (u32 i = 0; i < 4; i++) {
            if (mChildren[i]) {
                mChildren[i]->UpdateActualBoundingBox();
                mActualBox.Add(&mChildren[i]->mActualBox.mMin, 1);
                mActualBox.Add(&mChildren[i]->mActualBox.mMax, 1);
            }
        }
    }
}

void EQuadTree::GetSMSListForFrustumVisibility(E3DWindow *window, TArray<u32, TArrayDefaultAllocator> &list)
{
    if (mShader) {
        if (window->Test(mActualBox) != 1)
            list.Add((u32 &)mShader->mIndex);
    } else if (window->Test(mActualBox) != 1) {
        for (u32 i = 0; i < 4; i++) {
            if (mChildren[i])
                mChildren[i]->GetSMSListForFrustumVisibility(window, list);
        }
    }
}

void EQuadTree::GetSMSListForFrustumVisibility(E3DWindow *window, TArray<u32, TArrayDefaultAllocator> &list,
                                               TArray<u32, TArrayDefaultAllocator> &wanted,
                                               TArray<EVec3, TArrayDefaultAllocator> &centers)
{
    if (mShader) {
        if (window->Test(mActualBox) != 1 && wanted.Search((u32 &)mShader->mIndex) != -1) {
            list.Add((u32 &)mShader->mIndex);
            centers.Add(mActualBox.Center());
        }
    } else if (window->Test(mActualBox) != 1) {
        for (u32 i = 0; i < 4; i++) {
            if (mChildren[i])
                mChildren[i]->GetSMSListForFrustumVisibility(window, list, wanted, centers);
        }
    }
}
