#include "game/PlumbBob.h"
#include "engine/graphics/ERC.h"
#include "engine/manager/EModelManager.h"
#include "engine/resource/ERModel.h"
#include "common/EGlobal.h"
#include "game/CameraDirector.h"
#include "game/GameData.h"
#include "game/interactor/CameraManager.h"
#include "game/level/ELevelDrawData.h"

// Physics' constructor, inlined below as its destructor is; the interactors call it out of
// line (0x34DC18). The last word has no name yet.
inline Physics::Physics()
    : mPos(0.0f), mVelocity(0.0f), mAcceleration(0.0f), mDrag(0.0f), mMaxVelocity(0.0f)
{
    pad_0x2c = 0;
}

// Wii's order: one directional light, the shadow's entry drawn by the callback at layer
// 0x800, and flags 0 and 4 set.
PlumbBob::PlumbBob()
    : mTargetPos(0.0f), field_0x134(0.0f), field_0x140(1.0f), field_0x144(1.0f),
      field_0x148(0), field_0x14c(0), field_0x150(0.0f), mFlags(0), mState(0),
      field_0x15c(0), field_0x160(0), mModel(0), field_0x168(0), mOwner(0)
{
    mLights.mNumDirectional = 1;
    mLights.mNumPoints = 0;
    mOrderEntry.SetDefaults();
    mOrderEntry.field_0x4 = 0x800;
    mOrderEntry.mCallback = PlumbBobOrderTableCallback;
    mFlags.setFlag(0, true);
    mFlags.setFlag(1, false);
    mFlags.setFlag(2, false);
    mFlags.setFlag(3, false);
    mFlags.setFlag(4, true);
}

// The second argument is used as the marker itself, on the Wii too.
void PlumbBob::PlumbBobOrderTableCallback(ELevelDrawData &data, EOrderTableData *entry)
{
    ((PlumbBob *)entry)->DrawShadow(data.mRC);
    data.DirtyShader();
    data.DirtyModelMatrix();
    data.DirtyViewMatrix();
    data.DirtyLights();
}

void PlumbBob::StartupAll()
{
    CreateInstance();
    if (GetPlumbob())
        GetPlumbob()->Startup();
}

void PlumbBob::ShutdownAll()
{
    if (s_pPlumbBob) {
        s_pPlumbBob->Shutdown();
        delete s_pPlumbBob;
        s_pPlumbBob = 0;
    }
}

void PlumbBob::Startup()
{
    if (!mModel) {
        mModel = new PlumbBobModel;
        SetModel(0x6D1F0956);
        SetShadow(0);
        mModel->mHeight = s_plumbBobParms.mHeight;
    }
}

void PlumbBob::Shutdown()
{
    mStack.Reset();
    mOwner = 0;
    delete mModel;
    mModel = 0;
}

// Physics' destructor. The interactors call it out of line (0x34DC58, just before this file's
// code, as its constructor 0x34DC18 is); PlumbBob's destructor inlines it, so it is visible here.
inline Physics::~Physics()
{
}

PlumbBob::~PlumbBob()
{
    mStack.Reset();
    mOwner = 0;
    delete mModel;
    mModel = 0;
}

// States 5 and 6 let the marker go: it starts upwards from where it is.
void PlumbBob::SetState(int state)
{
    if (state != mState) {
        mState = state;
        switch (state) {
        case 5:
        case 6:
            mTargetPos = PhysicsGetPos();
            PhysicsSetDrag(0.0f);
            PhysicsSetVelocity(EVec3(0.0f, 0.0f, s_plumbBobParms.mReleaseVelocity));
            PhysicsSetMaxVelocity(s_plumbBobParms.mReleaseMaxVelocity);
            PhysicsSetAcceleration(EVec3(0.0f, 0.0f, s_plumbBobParms.mReleaseAcceleration));
            field_0x168 = 0;
            break;
        }
    }
}

u32 PlumbBob::SetModel(u32 id)
{
    if (mModel)
        return mModel->SetModel(id);
    return 0;
}

u32 PlumbBob::SetShadow(u32 id)
{
    if (mModel)
        return mModel->SetShadow(id);
    return 0;
}

void PlumbBob::SetPlayerColor()
{
    mLights.mDirectional[0].mColor = s_plumbBobParms.mColor;
    mLights.mAmbient = EVec3(s_plumbBobParms.mColor.x * s_plumbBobParms.mAmbient,
                             s_plumbBobParms.mColor.y * s_plumbBobParms.mAmbient,
                             s_plumbBobParms.mColor.z * s_plumbBobParms.mAmbient);
}

void PlumbBob::DrawShadow(ERC *rc)
{
    rc->Lights(&mLights);
    mModel->mPos = PhysicsGetPos();
    mModel->DrawShadow(rc);
}

void PlumbBobParms::Calculate()
{
    mBobRate = 1.0f / mBobTime;
}

PlumbBobModel::PlumbBobModel()
    : field_0x0(1.0f), field_0x4(1.0f), field_0x8(0.0f), mPos(EVec3(0.0f)),
      mHeight(PlumbBob::s_plumbBobParms.mHeight), field_0x1c(0.0f), field_0x20(0), field_0x24(0),
      mModel(0), mShadow(0), field_0x30(0.0f), field_0x34(0.0f), field_0x38(0)
{
}

PlumbBobModel::~PlumbBobModel()
{
    RESOURCE_DELREF(mModel);
    RESOURCE_DELREF(mShadow);
}

u32 PlumbBobModel::SetModel(u32 id)
{
    u32 old = 0;
    if (mModel)
        old = mModel->field_0x8;
    if (id != old) {
        if (mModel) {
            mModel->DelRef();
            mModel = 0;
        }
        if (id)
            mModel = (ERModel *)_modelman.AddRef(id, 0, 0);
    }
    return old;
}

u32 PlumbBobModel::SetShadow(u32 id)
{
    u32 old = 0;
    if (mShadow)
        old = mShadow->field_0x8;
    if (id != old) {
        if (mShadow) {
            mShadow->DelRef();
            mShadow = 0;
        }
        if (id)
            mShadow = (ERModel *)_modelman.AddRef(id, 0, 0);
    }
    return old;
}

// Wii: a row of EMat4 is an EVec4 (EMat4::operator[]), and setting one from an EVec3 is
// EVec4's operator=. It has to be a member: a helper taking both references is folded away.
struct MatrixRow {
    f32 x, y, z, w;
    f32 &operator[](int i) { return (&x)[i]; }
    MatrixRow &operator=(const EVec3 &v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
};

// The shadow lies flat on the ground under the marker.
void PlumbBobModel::DrawShadow(ERC *rc)
{
    if (mShadow) {
        EMat4 matrix;
        matrix.Id();
        MatrixRow &row = *(MatrixRow *)matrix.m[3];
        row = mPos;
        row[2] = 0.0f;
        matrix.PreScale(mShadow->mScale);
        rc->ModelMatrices(&matrix, 1);
        mShadow->Draw(rc);
    }
}

void PlumbBobModel::Draw(ERC *rc)
{
    if (mModel) {
        rc->ModelMatrices(&mMatrix, 1);
        mModel->Draw(rc);
    }
}

PlumbBob *PlumbBob::Instance(const PlumbBobOwner *owner)
{
    CreateInstance();
    if (s_pPlumbBob && s_pPlumbBob->mOwner == owner)
        return s_pPlumbBob;
    return 0;
}

void PlumbBobOwner::GrabPlumbBob(PlumbBobOwner *owner) const
{
    if (PlumbBob::GetCreateOwner() != owner) {
        PlumbBob::SetOwner(owner);
    }
}

// How wide the marker is and how high its top is above the Sim.
void PlumbBobModel::GetExtents(EVec2 &extents) const
{
    if (mModel) {
        ERModel *model = mModel;
        extents.x = mModel->mScale * (model->mBound.mMax.x - model->mBound.mMin.x) * field_0x0;
        extents.y = mHeight;
        extents.y += mPos.z;
        f32 depth = mModel->mScale * (model->mBound.mMax.z - model->mBound.mMin.z) * 0.5f;
        if (field_0x0 > 1.0f)
            extents.y += (field_0x0 - 1.0f) * depth;
        extents.y += depth * field_0x0 * field_0x4;
    }
}

extern f32 _dt; // 0x49FDC4

static inline f32 WrapAngle(f32 angle)
{
    return angle >= 5.4977875f ? (angle <= 6.2831855f ? angle : 5.4977875f) : 6.2831855f;
}

// Wii: BlendFloat, with the sum the other way round from CameraManager.h's.
static inline f32 BlendOffset(f32 t, f32 a, f32 b) { return a + t * (b - a); }

// Wii: EVec4's assignment from an EVec3.
static inline void SetRow(EVec3 &row, const EVec3 &v)
{
    row.x = v.x;
    row.y = v.y;
    row.z = v.z;
}

void PlumbBobModel::Update()
{
    if (!mModel)
        return;
    mMatrix.Id();
    if (field_0x24) {
        field_0x34 += PlumbBob::s_plumbBobParms.mRotateSpeed * _dt;
        field_0x34 = WrapAngle(field_0x34);
        mMatrix.RotateZ(field_0x34);
    }
    field_0x1c = mHeight;
    if (field_0x20) {
        field_0x30 += _dt;
        if (field_0x30 > PlumbBob::s_plumbBobParms.mBobTime * 2.0f) {
            field_0x30 = 0.0f;
            field_0x38 = 1 - field_0x38;
        }
        field_0x1c += BlendOffset(field_0x30 * (PlumbBob::s_plumbBobParms.mBobRate * 0.5f),
                                  PlumbBob::s_plumbBobParms.mBobOffsets[field_0x38],
                                  PlumbBob::s_plumbBobParms.mBobOffsets[1 - field_0x38]);
    }
    if (field_0x8 != 0.0f)
        mMatrix.PostRotateX(field_0x8);
    SetRow(*(EVec3 *)mMatrix.m[3], mPos);
    mMatrix.PreScaleOutOfLine(EVec3(field_0x0, field_0x0, field_0x0 * field_0x4));
    if (field_0x0 > 1.0f) {
        f32 height = mModel->field_0x80.mMax.z - mModel->field_0x80.mMin.z;
        field_0x1c += height * mModel->mScale * 0.5f * (field_0x0 - 1.0f);
    }
    mMatrix.m[3][2] += field_0x1c;
    mMatrix.PreScale(mModel->mScale);
}

// Once a frame: moves the marker to its target, scales it by the camera's zoom and by its
// pulse, and swaps models through a shrink and a grow.
void PlumbBob::Update(int)
{
    mFlags.setFlag(1, false);
    mFrameUpdateCount++;
    if (mFrameUpdateCount >= 2)
        return;
    mPos = mTargetPos;
    f32 zoom = _gd.GetPlayerCamera()->GetCurZoomRatio();
    if (!_globals.mCameraDirector->IsInControl())
        mModel->field_0x0 = (s_plumbBobParms.mFarScale - 1.0f) * zoom + 1.0f;
    else
        mModel->field_0x0 = 1.0f;
    switch (field_0x15c) {
    case 0:
        field_0x148 = 0;
        field_0x144 = 1.0f;
        break;
    case 1: {
        f32 step = _dt * 3.0f;
        if (field_0x148 >= 0) {
            field_0x144 += step;
            if (field_0x144 > 1.25f)
                field_0x148 = -1;
        } else {
            field_0x144 -= step;
            if (field_0x144 < 0.8f)
                field_0x148 = 1;
        }
        mModel->field_0x0 *= field_0x144;
        break;
    }
    }
    f32 speed = _dt * 6.0f;
    if (field_0x150 > 3.0f)
        field_0x160 = 0;
    u32 id;
    int pulse;
    switch (field_0x160) {
    case 1:
        id = 0xCBF05EF5;
        pulse = 1;
        field_0x150 = 0.0f;
        field_0x160 = 0;
        break;
    // The same twice in the game: two tests that lead to one copy.
    case 2:
        id = 0x0CD5495D;
        pulse = 0;
        field_0x150 += _dt;
        break;
    case 3:
        id = 0x0CD5495D;
        pulse = 0;
        field_0x150 += _dt;
        break;
    case 0:
    default:
        field_0x150 = 0.0f;
        id = 0x6D1F0956;
        pulse = 0;
        break;
    }
    PlumbBobModel *model = mModel;
    u32 current = model ? model->mModel->field_0x8 : 0;
    if (current == 0x8AF61033 && field_0x140 == 1.0f && field_0x160 == 3) {
        if (model)
            model->SetModel(0x8AF61033);
        field_0x15c = pulse;
        field_0x14c = 0;
    } else if (current == id && field_0x140 == 1.0f) {
        field_0x15c = pulse;
        field_0x14c = 0;
    } else {
        if (current != id) {
            if (field_0x14c >= 0) {
                field_0x140 += speed;
                if (field_0x140 > 1.2f)
                    field_0x14c = -1;
            } else {
                field_0x140 -= speed;
                if (field_0x140 <= speed) {
                    if (mModel)
                        mModel->SetModel(id);
                    field_0x14c = 1;
                }
            }
        } else {
            if (field_0x14c >= 0) {
                field_0x140 += speed;
                if (field_0x140 >= 1.2f)
                    field_0x14c = -1;
            } else {
                field_0x140 -= speed;
                if (field_0x140 <= 1.0f)
                    field_0x140 = 1.0f;
            }
        }
        mModel->field_0x0 *= field_0x140;
    }
    if (mModel) {
        mModel->mPos = mPos;
        mModel->Update();
    }
}
