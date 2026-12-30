#include "game/ESpriteRenderInline.h"
#include "common/EGlobal.h"
#include "engine/manager/EShaderManager.h"
#include "game/EHouse.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/ERLevel.h"

extern f32 _dt; // 0x49FDC4

// Wii: EHouse::InsertHouseObject, which PS2 also inlines here.
inline void InsertInHouse(EHouse *house, EOrderTableData *data)
{
    if (house->mLevel && data) {
        data->mOwner = &house->mInstance;
        house->mLevel->InsertHouseObject(data);
    }
}

ESpriteRender::ESpriteRender()
{
    mMarked = 0;
    mMarkedAsNew = 0;
    mSkillMeterState = 0;
    mSkillMeterValue = 0.0f;
    mMeterModel = 0;
    mSkillMeterTime = 0.0f;
    mObject = 0;
    mShader = 0;
    mShader2 = 0;
    mShader3 = 0;
    mOrder.SetDefaults();
    mOrder.mCallback = SpriteRenderOrderTableCallback;
    mOrder.mPlayer = (int)this;
    mShaderID = 0;
    mShaderID2 = 0;
    mShaderID3 = 0;
    mShader4 = 0;
    mShaderID4 = 0;
    mShader5 = 0;
    mShaderID5 = 0;
}

ESpriteRender::~ESpriteRender()
{
    DeleteShaders();
    RELEASE_REF(mMeterModel);
    mObject = 0;
}

void ESpriteRender::DeleteShaders()
{
    if (mShader)
        mShader->DelRef();
    else if (mShaderID)
        _shaderman.DelRefAsync(mShaderID, (EResourceManager::DelRefMode)1);
    mShaderID = 0;
    mShader = 0;

    if (mShader2)
        mShader2->DelRef();
    else if (mShaderID2)
        _shaderman.DelRefAsync(mShaderID2, (EResourceManager::DelRefMode)1);
    mShaderID2 = 0;
    mShader2 = 0;

    if (mShader3)
        mShader3->DelRef();
    else if (mShaderID3)
        _shaderman.DelRefAsync(mShaderID3, (EResourceManager::DelRefMode)1);
    mShaderID3 = 0;
    mShader3 = 0;

    if (mShader4)
        mShader4->DelRef();
    else if (mShaderID4)
        _shaderman.DelRefAsync(mShaderID4, (EResourceManager::DelRefMode)1);
    mShader4 = 0;
    mShaderID4 = 0;

    if (mShader5)
        mShader5->DelRef();
    else if (mShaderID5)
        _shaderman.DelRefAsync(mShaderID5, (EResourceManager::DelRefMode)1);
    mShader5 = 0;
    mShaderID5 = 0;
}

void ESpriteRender::Update()
{
    if (mMarked)
        return;
    if (mShaderID && !mShader)
        mShader = (ERShader *)_shaderman.GetRef(mShaderID);
    if (mShaderID2 && !mShader2)
        mShader2 = (ERShader *)_shaderman.GetRef(mShaderID2);
    if (mShaderID3 && !mShader3)
        mShader3 = (ERShader *)_shaderman.GetRef(mShaderID3);
    if (mShaderID4 && !mShader4)
        mShader4 = (ERShader *)_shaderman.GetRef(mShaderID4);
    if (mShaderID5 && !mShader5)
        mShader5 = (ERShader *)_shaderman.GetRef(mShaderID5);

    SpriteSlot *slot = mObject->GetSpriteSlot();
    UpdateSkillMeter();
    if (!slot->IsActive()) {
        if (mObject->mSelector->GetIsPerson()) {
            SetSkillMeterState(0);
            SetPlumbBobState((ESim *)mObject->mESimPerson, 0);
        }
    } else if (mObject->mSelector->GetIsPerson()) {
        if (mShaderID) {
            ESim *sim = (ESim *)mObject->mESimPerson;
            if (sim->mPlumbBobState == 0)
                SetPlumbBobState(sim, 10);
        }
    }
}

void ESpriteRender::DrawIntoOrderTable()
{
    if (!_globals.mHouse || mMarked)
        return;
    SpriteSlot *slot = mObject->GetSpriteSlot();
    if (!slot->IsActive())
        return;
    ISimInstance *instance = (ISimInstance *)mObject->GetISimInstance();
    if (!instance)
        return;

    EVec3 pos;
    if (instance->mObject && instance->mObject->mSelector->GetIsPerson()) {
        ((SAnimator *)instance->mObject->GetPerson()->mAnimator)->GetBonePos((SAnimator::BoneIdx)2, pos);
        pos.z += slot->mAltOffset;
    } else {
        pos = instance->GetBounds()->Center();
        pos.z = slot->mAltOffset;
    }
    E3DWindow *window = (E3DWindow *)EWindow::m_pCurrent3DWindow;
    if (window)
        pos += Scale(*(EVec4 *)window->mCamera.m[2], 0.125f);
    mPos = pos;
    mOrder.mPos = &mPos;
    if (instance->mObject->IsPerson()) {
        cXPerson *person = ((ESim *)instance->mObject->mESimPerson)->mPerson;
        if (person)
            person->IsSelected();
    }
    InsertInHouse(_globals.mHouse, &mOrder);
}

void ESpriteRender::SpriteRenderOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry)
{
    ((ESpriteRender *)entry->mPlayer)->DrawDirectly(data.mRC);
    data.DirtyShader();
    data.DirtyModelMatrix();
    data.DirtyViewMatrix();
}

void ESpriteRender::SetSkillMeterState(int state)
{
    switch (state) {
    case 0:
        if (mSkillMeterState == 1) {
            mSkillMeterState = 5;
            mSkillMeterTime = 0.0f;
        } else if (mSkillMeterState == 2) {
            mSkillMeterState = 6;
            mSkillMeterTime = 0.0f;
        } else if (mSkillMeterState != 0 && mSkillMeterState != 5 && mSkillMeterState != 6
                   && mSkillMeterState != 7) {
            RELEASE_REF(mMeterModel);
            ((ESim *)mObject->mESimPerson)->mSkillMeterRenderer = 0;
            mSkillMeterState = 7;
            mSkillMeterTime = 0.0f;
        }
        break;
    case 1:
        if (mSkillMeterState == 0) {
            mSkillMeterState = 3;
            mSkillMeterTime = 0.0f;
        } else if (mSkillMeterState != 1 && mSkillMeterState != 3 && mSkillMeterState != 8) {
            RELEASE_REF(mMeterModel);
            mMeterModel = (ERModel *)_modelman.AddRef(kSkillMeterModel, 0, 0);
            mSkillMeterState = 8;
            mSkillMeterTime = 0.0f;
        }
        break;
    case 2:
        if (mSkillMeterState == 0) {
            mSkillMeterState = 4;
            mSkillMeterTime = 0.0f;
        } else if (mSkillMeterState != 2 && mSkillMeterState != 4 && mSkillMeterState != 9) {
            RELEASE_REF(mMeterModel);
            ((ESim *)mObject->mESimPerson)->mSkillMeterRenderer = this;
            mMeterModel = (ERModel *)_modelman.AddRef(kSkillMeterModel, 0, 0);
            mSkillMeterState = 9;
            mSkillMeterTime = 0.0f;
        }
        break;
    case 10:
        mSkillMeterState = state;
        break;
    }
}

void ESpriteRender::UpdateSkillMeter()
{
    if (mSkillMeterState >= 3 && mSkillMeterState <= 9)
        mSkillMeterTime += _dt;
    EVec3 a;
    EVec3 b;
    UpdateSkillMeter(a, b);
}

// The loop is shorter than six instructions and the game pads it with a nop before its branch;
// tools/asm_filter.py refuses the branch the compiler leaves here, so there is no count. Logic
// complete.
#ifdef NON_MATCHING
void ESpriteRenderMan::Update()
{
    for (ENodeListNode *node = mList.mHead; node; node = node->mNext)
        ((ESpriteRender *)node->mData)->Update();
    RemoveMarkedSprites();
}
#endif

void ESpriteRenderMan::RemoveMarkedSprites()
{
    ENodeListNode *node = mList.mHead;
    while (node) {
        ENodeListNode *next = node->mNext;
        ESpriteRender *sprite = (ESpriteRender *)node->mData;
        if (sprite->mMarked) {
            Remove((NLIteratorPtrType *)node);
            delete sprite;
        } else if (sprite->mMarkedAsNew) {
            sprite->SetSprite();
        }
        node = next;
    }
}

// As Update: the loops the filter refuses.
#ifdef NON_MATCHING
void ESpriteRenderMan::DrawIntoOrderTable()
{
    for (ENodeListNode *node = mList.mHead; node; node = node->mNext)
        ((ESpriteRender *)node->mData)->DrawIntoOrderTable();
}

void ESpriteRenderMan::DrawDirectly(ERC *rc)
{
    for (ENodeListNode *node = mList.mHead; node; node = node->mNext)
        ((ESpriteRender *)node->mData)->DrawDirectly(rc);
}
#endif
