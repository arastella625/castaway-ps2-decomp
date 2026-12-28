#include "game/level/EMidLotInstance.h"
#include "engine/core/EEngine.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/EPS2RC.h"
#include "game/EHouse.h"
#include "game/ISimInstance.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/EOrderTableData.h"

// EMidLotInstance's drawing. A file of its own because EEngine.h and SoundPlayer.h, which
// EMidLotInstance.cpp needs, can't be included together.

// These come first: the game calls DrawSetup and DrawFinish here, and has them inline below.
void BranchInstance::Draw(ERC *rc, const TreeInstance *tree, InstanceData *data)
{
    if (!data)
        data = (InstanceData *)&mBoundSphere;
    if (data->mModel) {
        bool sort = mFade < 1.0f;
        EOrderTableData entry;
        entry.mPos = &data->mBoundSphere.mCenter;
        entry.mOwner = this;
        entry.field_0x30[1] = (int)data;
        entry.field_0x30[2] = 4;
        entry.mCallback = BranchMidOrderTableCallback;
        entry.mPlayer = (int)tree;
        if (!sort)
            DrawSetup(rc, data);
        DrawDigests(rc, entry, sort, data);
        if (!sort)
            DrawFinish(rc);
    }
}

void BranchInstance::Draw(ERC *rc, const ISimInstance *instance, InstanceData *data)
{
    if (!data)
        data = (InstanceData *)&mBoundSphere;
    if (data->mModel) {
        bool sort = mFade < 1.0f;
        EOrderTableData entry;
        entry.mPos = &data->mBoundSphere.mCenter;
        entry.mOwner = this;
        entry.field_0x30[1] = (int)data;
        entry.field_0x30[2] = 4;
        entry.mCallback = BranchSimOrderTableCallback;
        entry.mPlayer = (int)instance;
        if (!sort)
            DrawSetup(rc, data);
        DrawDigests(rc, entry, sort, data);
        if (!sort)
            DrawFinish(rc);
    }
}

inline void EMidLotInstance::DrawSetup(ERC *rc, InstanceData *data)
{
    if (mObject->mCharacterID) {
        EMat4 *matrices = mAnim.mNodeMatrices;
        int count = GetNodeCount(mAnim.mCharacter);
        if (mMatsInDLs)
            rc->ModelMatrixList(matrices, count);
        else
            rc->ModelMatrices(matrices, count);
    } else {
        rc->ModelMatrices(&mMatrix, 1);
    }
    rc->Lights(&data->mLights);
    rc->SetAlpha(mFade);
}

inline void EMidLotInstance::DrawFinish(ERC *rc)
{
    if (mFade != 1.0f)
        rc->SetAlpha(1.0f);
    if (!mParticles.IsEmpty()) {
        for (NLIteratorPtrType *node = mParticles.Head(); node; node = node->mNext)
            mParticles.GetValue(node)->UpdateEffectPosAndAlphaFade(*mAnim.Controller(), 0.0f, mTranslation,
                                                                  &mBoundSphere.mCenter, 1.0f);
    }
}

void EMidLotInstance::DrawDigests(ERC *rc, EOrderTableData &entry, bool sort, InstanceData *data)
{
    Digest *digest = data->mDigests;
    int count = data->mNumDigests;
    for (int i = 0; i < count; i++) {
        EShaderDef &def = digest->mShader->GetShader()->mDef;
        bool ordered = false;
        if (sort || (digest->mFlags & 0x10000) || Digest::IsAlphaShader(def))
            ordered = true;
        if (ordered) {
            entry.field_0x8[0] = def.mSortOffset;
            entry.field_0x4 = def.mProperties & 0x7e00;
            if (!entry.field_0x4)
                entry.field_0x4 = 0x2000;
            entry.field_0x30[0] = i;
            mLevel->InsertInOrderTable(entry);
        } else {
            DrawDigest(rc, digest);
        }
        digest++;
    }
}

void EMidLotInstance::DrawDigest(ERC *rc, const DigestGeomShaderPtr *digest)
{
    digest->mShader->Select(rc, mModifiableColor);
    rc->DisplayList(digest->mDL);
}

void EMidLotInstance::Draw(ERC *rc)
{
    if (mModel) {
        bool sort = mFade < 1.0f;
        EOrderTableData entry;
        entry.mPos = &mBoundSphere.mCenter;
        entry.mOwner = this;
        entry.field_0x30[2] = 4;
        entry.mCallback = MidlotOrderTableCallback;
        if (!sort)
            DrawSetup(rc, (InstanceData *)&mBoundSphere);
        DrawDigests(rc, entry, sort, (InstanceData *)&mBoundSphere);
        if (!sort)
            DrawFinish(rc);
    }
}

void EMidLotInstance::DrawShadow(ELevelDrawData &data)
{
    if (mModel) {
        if (mObject->mCharacterID) {
            EMat4 *matrices = mAnim.mNodeMatrices;
            int count = GetNodeCount(mAnim.mCharacter);
            if (mMatsInDLs)
                data.mRC->ModelMatrixList(matrices, count);
            else
                data.mRC->ModelMatrices(matrices, count);
        } else {
            data.mRC->ModelMatrices(&mMatrix, 1);
        }
        Digest *digest = mDigests;
        int count = mNumDigests;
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

void EMidLotInstance::DrawWithShadow(ELevelDrawData &data, EMat4 &mat, f32 alpha)
{
    if (mModel) {
        if (mObject->mCharacterID) {
            EMat4 *matrices = mAnim.mNodeMatrices;
            int count = GetNodeCount(mAnim.mCharacter);
            if (mMatsInDLs)
                data.mRC->ModelMatrixList(matrices, count);
            else
                data.mRC->ModelMatrices(matrices, count);
        } else {
            data.mRC->ModelMatrices(&mMatrix, 1);
        }
        data.mRC->Lights(&((InstanceData *)&mBoundSphere)->mLights);
        EShader::SetShadowAlpha(alpha);
        ((EPS2RC *)data.mRC)->SetShadowModes();
        data.mRC->Texture(_pGfx->GetShadowMapTexture(), 0);
        data.mRC->TextureMatrix(&mat, (ETCTransformSource)0, 0, 0, 0);
        Digest *digest = mDigests;
        int count = mNumDigests;
        while (count) {
            data.mRC->DisplayList(digest->mDL);
            count--;
            digest++;
        }
    }
}

void EMidLotInstance::MidlotOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry)
{
    EMidLotInstance *owner = (EMidLotInstance *)entry->mOwner;
    Digest *digest = &owner->mDigests[entry->field_0x30[0]];
    if (digest->mFlags & 0x200) {
        ERLevel *level = _pEngine->GetCurrentLevel();
        if (level) {
            entry->field_0x1c = (int)level->GetSkyLights();
            data.Lights((ELights *)entry->field_0x1c);
            entry->field_0x18 = (int)&data;
            entry->mPos = &s_vDistantPointToForceSkySortOrder;
        }
    }
    owner->DrawSetup(data.mRC, (InstanceData *)&owner->mBoundSphere);
    owner->DrawDigest(data.mRC, digest);
    owner->DrawFinish(data.mRC);
}
