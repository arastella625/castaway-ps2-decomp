#include "game/level/EIStaticModel.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "engine/manager/EShaderManager.h"

// A virtual of EBaseInstance: slot 6 of EIStaticModel's vtable at 0x4B3028 holds it. The name
// list's "Write" came from the Wii's neighbouring symbol.
void EIStaticModel::GetBoundSphere(EBoundSphere &sphere)
{
    sphere = mBoundSphere;
}

void EIStaticModel::SetModel(u32 id, bool b, EInstance *parent, EAnimController *anim)
{
    mModelID = id;
    field_0x180 = b;
    SetPortalType(0);
    Setup(parent, anim);
}

// The model's own scale goes into the drawing matrix, not into the orientation kept for
// GetOrient.
void EIStaticModel::SetOrient(const EMat4 &orient)
{
    mOrient = orient;
    mMatrix = orient;
    f32 scale = mModel ? mModel->mScale : 1.0f;
    if (scale != 1.0f)
        mMatrix.PreScale(scale);
    SetupBounds();
}

bool EIStaticModel::HasModifiableColor()
{
    if (mModel)
        return mModel->HasModifiableColor();
    return false;
}

// Wii: ChangeShader. Every sub-model shader with the old id gets the new shader in its digest.
void EIStaticModel::ChangeShader(u32 oldShader, u32 newShader)
{
    if (mModel) {
        Digest *digest = mDigests;
        for (int i = 0; i < mModel->mSubModels.GetCount(); i++) {
            ESubModel &sub = mModel->mSubModels[i];
            for (int j = 0; j < sub.mShaders.GetCount(); j++) {
                if (sub.mShaders[j].mShaderId == oldShader) {
                    digest->mShader->DelRef();
                    digest->mShader = _shaderman.AddRef(newShader, 0, 0);
                }
                digest++;
            }
        }
    }
}

void EIStaticModel::DeallocateModel()
{
    if (mModel) {
        mModel->DelRef();
        mModel = 0;
    }
    for (int i = 0; i < mNumDigests; i++)
        mDigests[i].mShader->DelRef();
    mNumDigests = 0;
    MainHeap()->Free(mDigests);
    mDigests = 0;
    mModifiableColor = 0;
}

void EIStaticModel::RebuildShaders()
{
    if (mModel) {
        for (int i = 0; i < mNumDigests; i++)
            mDigests[i].mShader->DelRef();
        mNumDigests = 0;
        MainHeap()->Free(mDigests);
        mDigests = 0;
        BuildDigests();
    }
}

// Wii: SetupModel, with DeallocateModel inlined on PS2. The name list has this address as
// DeallocateModel and 0x194A10 as SetupModel; the bodies say otherwise.
void EIStaticSubModel::SetupModel()
{
    DeallocateModel();
    mModel = (ERModel *)_modelman.AddRef(mModelID, 0, 0);
    BuildDigests();
}

// BUG?: the test lets an index equal to the count through (Wii too); BuildDigests then reads one
// sub-model past the end.
void EIStaticSubModel::RebuildShaders()
{
    for (int i = 0; i < mNumDigests; i++)
        mDigests[i].mShader->DelRef();
    mNumDigests = 0;
    MainHeap()->Free(mDigests);
    mDigests = 0;
    if (mModel && mSubModelIndex <= mModel->mSubModels.GetCount())
        BuildDigests();
}
