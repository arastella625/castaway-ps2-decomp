#include "game/ui/core/UI2D.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EShaderManager.h"

UI2D::UI2D()
{
    mHead = 0;
    mTail = 0;
    mFree = 0;
    MakeRecords(400);
    mDefaultShader = _shaderman.EResourceManager::AddRef(0x9F93FF74, 0, 0);
}

UI2D::~UI2D()
{
    if (mDefaultShader)
        _shaderman.DelRef(mDefaultShader, 1);
    DeleteRecords();
}

void UI2D::AddEntry(const char *name, u32 shaderId, ERShader *shader, const char *bank, int a)
{
    Record *record = TakeFree();
    Append(record);
    record->mName = name;
    record->mShaderId = shaderId;
    record->mBank = bank;
    record->mState = a;
    if (shader) {
        shader->AddRef();
        record->mShader = shader;
        record->mLoading = 0;
    } else {
        record->mShader = (ERShader *)_shaderman.EResourceManager::AddRefAsync(shaderId);
        if (record->mShader)
            record->mLoading = 0;
        else
            record->mLoading = 1;
    }
    if (record->mShader) {
        if (record->mShader->SupportsMultiShaderStates()) {
            record->mStatePending = 1;
            record->field_0x28 = record->mShader->SetShaderASyncForState(a & 0xff);
            if (record->field_0x28) {
                record->mStatePending = record->mShader->IsStateChangePending();
                if (!record->mStatePending) {
                    record->mStateId = record->mShader->GetMultiShaderStateID(a & 0xff);
                    if (record->mStateId)
                        _shaderman.EResourceManager::AddRef(record->mStateId, 0, 0);
                }
            }
        } else {
            record->mStatePending = 0;
        }
    }
}

void UI2D::RemoveEntry(Record *record)
{
    Unlink(record);
    if (record->mStateId)
        _shaderman.DelRef(record->mStateId, 1);
    if (record->mLoading) {
        _shaderman.DelRefAsync(mFree->mShaderId, 1);
    } else {
        if (mFree->mShader)
            mFree->mShader->DelRef();
    }
    mFree->mName = 0;
    mFree->mShaderId = 0;
    mFree->mState = 0;
    mFree->mBank = 0;
    mFree->mShader = 0;
    mFree->mLoading = 0;
    mFree->mStatePending = 0;
    mFree->mStateId = 0;
    mFree->field_0x28 = 0;
}

UI2DRecord *UI2D::FindEntry(const char *name)
{
    return Find(name);
}

int UI2D::InstallEntry(const char *name, u32 shader, const char *bank, int a)
{
    if (mFree) {
        Record *record = FindEntry(name);
        if (record)
            RemoveEntry(record);
        AddEntry(name, shader, 0, bank, a);
        return 1;
    }
    return 0;
}

int UI2D::InstallEntry(const char *name, ERShader *shader, const char *bank, int a)
{
    if (shader == 0)
        return 0;
    if (mFree) {
        Record *record = FindEntry(name);
        if (record)
            RemoveEntry(record);
        AddEntry(name, 0, shader, bank, a);
        return 1;
    }
    return 0;
}

int UI2D::UnInstallEntry(const char *name)
{
    Record *record = Find(name);
    if (record) {
        RemoveEntry(record);
        return 1;
    }
    return 0;
}

int UI2D::UnInstallAllEntries(const char *bank)
{
    int found = 0;
    Record *record = mHead;
    while (record != 0) {
        Record *next = record->mNext;
        if (record->mBank == bank) {
            RemoveEntry(record);
            found = 1;
        }
        record = next;
    }
    return found;
}

bool UI2D::ContainsEntry(const char *name)
{
    return Find(name) != 0;
}

ERShader *UI2D::GetShader(const char *name)
{
    Record *record = Find(name);
    if (record == 0)
        return 0;
    if (record->mLoading || record->mShader == 0) {
        record->mShader = (ERShader *)_shaderman.GetRef(record->mShaderId);
        if (record->mShader == 0)
            return (ERShader *)mDefaultShader;
        if (record->mShader->SupportsMultiShaderStates()) {
            record->field_0x28 = record->mShader->SetShaderASyncForState(record->mState & 0xff);
            record->mStatePending = 1;
        }
        record->mLoading = 0;
    }
    if (record->mStatePending) {
        if (record->field_0x28) {
            record->mShader->Update(0.0f, 0, 0, 0);
            record->mStatePending = record->mShader->IsStateChangePending();
            if (record->mStatePending)
                return (ERShader *)mDefaultShader;
            record->mStateId = record->mShader->GetMultiShaderStateID(record->mState & 0xff);
            if (record->mStateId)
                _shaderman.EResourceManager::AddRef(record->mStateId, 0, 0);
        } else {
            record->field_0x28 = record->mShader->SetShaderASyncForState(record->mState & 0xff);
            return (ERShader *)mDefaultShader;
        }
    }
    if (record->mShader->SupportsMultiShaderStates()) {
        if (!record->mShader->SetShaderASyncForState(record->mState & 0xff))
            return (ERShader *)mDefaultShader;
        record->mShader->Update(0.0f, 0, 0, 0);
        if (record->mShader->mState != record->mState)
            return (ERShader *)mDefaultShader;
    }
    return record->mShader;
}

UI2DRecord::~UI2DRecord()
{
}
