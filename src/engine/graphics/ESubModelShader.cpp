#include "engine/graphics/ESubModel.h"
#include "engine/graphics/EGraphics.h"

template <> TArray<ESubModelShader, TArrayERModelAllocator>::TArray()
{
    Init();
}

template <> TArray<ESMSStrip, TArrayERModelAllocator>::TArray()
{
    Init();
}

template <> void TArray<ESMSStrip, TArrayERModelAllocator>::FreeAll()
{
    Deallocate();
}

template <> TArray<ESMSStrip, TArrayERModelAllocator>::~TArray()
{
    Deallocate();
}

template <> TArray<ESubModelShader, TArrayERModelAllocator>::~TArray()
{
    Deallocate();
}

void ESubModelShader::DelRefSubResources()
{
    if (mShader) {
        mShader->DelRef();
        mShader = 0;
    }
}

void ESubModelShader::AddRefSubResources()
{
    if (mShaderId)
        mShader = (ERShader *)_shaderman.AddRef(mShaderId, 0, 0);
}

int ESubModelShader::TryIncrementSubResources()
{
    if (mShaderId && !_shaderman.TryIncrementResource(mShaderId, (EResource **)&mShader))
        return 0;
    return 1;
}

void ESubModelShader::Deallocate()
{
    DeallocateDisplayList(true);
    if (mShader) {
        mShader->DelRef();
        mShader = 0;
    }
    FreeStripResource(false);
    FreeMorphStripResource();
    FreeLatticeResource();
}

// The device says whether it may still be drawing the list, and is flushed if so.
void ESubModelShader::DeallocateDisplayList(bool flush)
{
    if (mDL) {
        bool needFlush = false;
        if (flush)
            needFlush = _pGfx->NeedFlushToDestroy(mDL);
        _pGfx->Destroy(mDL);
        mDL = 0;
        if (needFlush)
            _pGfx->Flush();
    }
}

void ESubModelShader::FreeStripResource(bool a)
{
    for (int i = 0; i < mStrips.GetCount(); i++)
        DeallocateStripData(&mStrips[i], a);
    if (!a)
        mStrips.FreeAll();
}

// A morph strip owns only its positions; the rest it shares with the strip it copies.
void ESubModelShader::FreeMorphStripResource()
{
    for (int i = 0; i < mStripsMorph.GetCount(); i++) {
        ESMSStrip *strip = &mStripsMorph[i];
        strip->field_0xc = 0;
        strip->field_0x14 = 0;
        strip->field_0x4 = 0;
        strip->field_0x10 = 0;
        strip->field_0x8 = 0;
        for (int j = 0; j < 4; j++)
            strip->field_0x1c[j] = 0;
        DeallocateStripData(strip, false);
    }
    mStripsMorph.FreeAll();
    MainHeap()->Free(mUserTargets);
    mUserTargets = 0;
    mNumUserTargets = 0;
    MainHeap()->Free(mBrowseTargets);
    mBrowseTargets = 0;
    mNumBrowseTargets = 0;
}

void ESubModelShader::FreeLatticeResource()
{
    if (mLattices) {
        for (int i = 0; i < mNumLattices; i++) {
            if (mLattices[i].mParameterVerts) {
                _modelman.Free(mLattices[i].mParameterVerts);
                mLattices[i].mParameterVerts = 0;
            }
        }
        _modelman.Free(mLattices);
        mLattices = 0;
    }
    mNumLattices = 0;
}

void ESubModelShader::DrawWireFrame(ERC *erc)
{
}

void ESubModelShader::AllocateMorphTargetArray(u32 browseCount, u32 regionCount)
{
    if (mUserTargets) {
        MainHeap()->Free(mUserTargets);
        mUserTargets = 0;
    }
    mNumUserTargets = regionCount * 2;
    mUserTargets = (ESubModelShader **)MainHeap()->MallocWrapper(mNumUserTargets * 4, 0);
    for (int i = 0; i < mNumUserTargets; i++)
        mUserTargets[i] = 0;
    if (mBrowseTargets) {
        MainHeap()->Free(mBrowseTargets);
        mBrowseTargets = 0;
    }
    mNumBrowseTargets = browseCount;
    mBrowseTargets = (ESubModelShader **)MainHeap()->MallocWrapper(mNumBrowseTargets * 4, 0);
    for (int j = 0; j < mNumBrowseTargets; j++)
        mBrowseTargets[j] = 0;
}

// Only a target whose strips have the same lengths can be blended in.
bool ESubModelShader::RegisterCurrentBrowseMorphTarget(ESubModelShader *target, int index)
{
    if (mStrips.mCount != target->mStrips.mCount)
        return false;
    for (int i = 0; i < mStrips.mCount; i++) {
        if (mStrips[i].mVertexCount != target->mStrips[i].mVertexCount)
            return false;
    }
    if (mStripsMorph.mCount == 0) {
        AllocateStripsMorph();
        ResetStripsMorph();
    }
    mBrowseTargets[index] = target;
    return true;
}

void ESubModelShader::UnregisterCurrentBrowseMorphTarget(int index)
{
    mBrowseTargets[index] = 0;
}

void ESubModelShader::UnregisterUserSelectedMorphTarget(int index)
{
    if (index < mNumUserTargets)
        mUserTargets[index] = 0;
}

// Moves up to two browse targets to a region's free places.
void ESubModelShader::PromoteCurrentBrowseMorphTarget(int *indices, int region)
{
    for (int i = 0; i < 2; i++) {
        int index = indices[i];
        if (index != -1 && mBrowseTargets[index] && !mUserTargets[region * 2 + i]) {
            mUserTargets[region * 2 + i] = mBrowseTargets[index];
            mBrowseTargets[index] = 0;
        }
    }
}

void ESubModelShader::ResetStripsMorph()
{
    int count = mStripsMorph.mCount;
    if (count) {
        for (int i = 0; i < count; i++) {
            u32 vertices = mStripsMorph[i].mVertexCount;
            if (mFlags & 0x10)
                memset(mStripsMorph[i].mPositions, 0, vertices * 8);
            else
                memset(mStripsMorph[i].mPositions, 0, vertices * 16);
        }
    }
}

void ESubModelShader::GetMinMaxX(f32 *min, f32 *max)
{
    for (int i = 0; i < mStrips.GetCount(); i++) {
        s16 *position = mStrips[i].mPositions;
        for (u32 j = 0; j < mStrips[i].mVertexCount; j++) {
            f32 x = position[j * 4];
            if (x <= *min)
                *min = x;
            if (x >= *max)
                *max = x;
        }
    }
}

bool ESubModelShader::CanColorBeModified()
{
    return false;
}
