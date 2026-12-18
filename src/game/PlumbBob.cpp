#include "game/PlumbBob.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EModelManager.h"
#include "engine/resource/ERModel.h"

// Wii: ELevelDrawData, what drawing the level passes around. The Dirty functions forget what
// was last sent, so the next draw sends it again.
class ELevelDrawData {
public:
    u8 pad_0x0[0x98];
    ERC *mRC;          // 0x98
    u32 pad_0x9c[3];
    int field_0xa8;    // 0xa8  the Wii's offsets too
    int field_0xac;    // 0xac
    int field_0xb0;    // 0xb0
    int field_0xb4;    // 0xb4
    int field_0xb8;    // 0xb8

    // Wii's names; inlined on PS2.
    void DirtyShader()
    {
        EShader::m_gLastShaderSet = 0;
        field_0xa8 = 0;
    }
    void DirtyModelMatrix()
    {
        field_0xac = 0;
        field_0xb4 = 0;
    }
    void DirtyViewMatrix() { field_0xb0 = 0; }
    void DirtyLights() { field_0xb8 = 0; }
};

// Physics' constructor, inlined below as its destructor is; the interactors call it out of
// line (0x34DC18). The last word has no name yet.
inline Physics::Physics()
    : mPos(0.0f), mVelocity(0.0f), mAcceleration(0.0f), mDrag(0.0f), mMaxVelocity(0.0f)
{
    pad_0x2c = 0;
}

// Wii: a function of its own in game/interactor; the order of the stores is the Wii's.
inline void EOrderTableData::SetDefaults()
{
    field_0x8[0] = 0;
    field_0x4 = 0x2000;
    mPos = 0;
    field_0x18 = 0;
    field_0x1c = 0;
    mOwner = 0;
    field_0x24 = 1.0f;
    mCallback = 0;
    mPlayer = 0;
    field_0x30[0] = 0;
    field_0x30[1] = 0;
    field_0x30[2] = 0;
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
