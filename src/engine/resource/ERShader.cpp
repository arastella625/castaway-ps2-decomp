#include "engine/graphics/ERShader.h"
#include "engine/graphics/EGraphics.h"
#include "engine/resource/ERTexture.h"
#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"
#include "engine/resource/EResourceRefInline.h"

// SafeDelete is the key function, so the vtable is emitted here.
void ERShader::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERShader::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERShader::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERShader::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERShader::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

// Wii: a clone forgets the manager that owns the original.
void ERShader::DetachClone()
{
    if (mManager) {
        mManager = 0;
    }
}

void *ERShader::operator new(unsigned int size)
{
    return _shaderman.Alloc(size, 8);
}

void *ERShader::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERShader::New()
{
    return new ERShader;
}

void ERShader::Construct(ERShader *object)
{
    new (object) ERShader;
}

void ERShader::Destruct(ERShader *object)
{
    object->ERShader::~ERShader();
}

void EShaderDef::Deallocate()
{
    if (mStates) {
        _shaderman.Free(mStates);
        mStates = 0;
    }
    if (mShaderIds) {
        _shaderman.Free(mShaderIds);
        mShaderIds = 0;
    }
}

ERShader::ERShader() : mShader(0), mOriginal(0), mIncoming(0), field_0x38(0), field_0x3c(0), field_0x40(0)
{
    mState = 0;
    field_0x5c = 0;
    mFlags = 0;
    mIncomingId = 0;
    mBlend = 0.0f;
    mStateIndex = 0;
    mLastStateIndex = 0;
    field_0x6e = 0;
    field_0x6f = 0;
    mBlendData = 0;
}

ERShader::~ERShader()
{
    Deallocate();
}

void ERShader::Deallocate()
{
    DelRefSubResources();
    EShader *shader = mShader;
    if (shader) {
        if (shader->mBuffers->field_0x8) {
            _shaderman.Free(shader->mBuffers->field_0x8);
            shader->mBuffers->field_0x8 = 0;
        }
        if (shader->mBuffers->field_0x4) {
            _shaderman.Free(shader->mBuffers->field_0x4);
            shader->mBuffers->field_0x4 = 0;
        }
        _pGfx->Destroy(mShader);
        mShader = 0;
    }
    field_0x38 = 0;
    mBlend = 0.0f;
    _shaderman.Free(field_0x3c);
    _shaderman.Free(field_0x40);
    EShaderBlend *blend = mBlendData;
    if (blend) {
        blend->~EShaderBlend();
        _shaderman.Free(blend);
    }
    field_0x3c = 0;
    field_0x40 = 0;
    mBlendData = 0;
}

void ERShader::DelRefSubResources()
{
    RemoveFromUpdateList();
    DeallocateIncomingShader();
    if ((mFlags >> 1) & 1) {
        if (mOriginal) {
            mOriginal->DelRef();
            mOriginal = 0;
        }
        mStateIndex = 0;
        mState = 0;
        for (int i = 0; i < mTextures.GetCount(); i++) {
            mTextures[i] = 0;
            mTextureIds[i] = 0;
        }
    } else {
        for (int i = 0; i < mTextures.GetCount(); i++) {
            if (mTextures[i] && (!mManager || mTextureIds[i]) && mTextures[i]->GetRefCount()) {
                mTextureIds[i] = mTextures[i]->field_0x8;
                mTextures[i]->DelRef();
                mTextures[i] = 0;
            }
        }
        for (u8 i = 0; i < field_0x38; i++) {
            if (field_0x3c[i]) {
                field_0x40[i] = field_0x3c[i]->field_0x8;
                field_0x3c[i]->DelRef();
                field_0x3c[i] = 0;
            }
        }
    }
}

void ERShader::DeallocateIncomingShader()
{
    if (mIncoming) {
        mIncoming->DelRef();
        mIncoming = 0;
    }
    if ((mFlags >> 2) & 1) {
        _shaderman.DelRefAsync(mIncomingId, (EResourceManager::DelRefMode)1);
        mIncomingId = 0;
        mFlags &= 0xFFFFFFFB;
    }
    mFlags &= 0xFFFFFFF7;
    EShaderBlend *blend = mBlendData;
    if (blend) {
        blend->~EShaderBlend();
        _shaderman.Free(blend);
    }
    mBlendData = 0;
    mBlend = 0.0f;
}

void ERShader::Refresh(EFile *file)
{
    if (file)
        Load(*file);
}

void ERShader::SetDefaultShaderState(int state)
{
    m_defaultState = state;
}

inline int ERShader::FindState(u8 state)
{
    int i;
    for (i = 0; i < mDef.mStateCount; i++) {
        if (mDef.mStates[i] == state)
            break;
    }
    return i;
}

bool ERShader::SetCurrentShaderForState(u8 state)
{
    if ((mFlags >> 1) & 1) {
        int i = FindState(state);
        if (i == mDef.mStateCount)
            return false;
        DeallocateIncomingShader();
        mStateIndex = i;
        mState = mDef.mStates[i];
        ChangeCurrentShader((ERShader *)_shaderman.AddRef(mDef.mShaderIds[i], 0, 0));
        return true;
    }
    return false;
}

u32 ERShader::GetMultiShaderStateID(int state)
{
    if (((mFlags >> 1) & 1) == 0)
        return 0;
    int i;
    for (i = 0; i < mDef.mStateCount; i++) {
        if (mDef.mStates[i] == (u8)state)
            break;
    }
    if (i == mDef.mStateCount)
        return 0;
    return mDef.mShaderIds[i];
}

// Starts loading the shader for a state. True when the state is the current one or on its way.
int ERShader::SetShaderASyncForState(int state)
{
    if ((mFlags >> 1) & 1) {
        if (mState == (u8)state)
            return true;
        if ((mFlags >> 2) & 1)
            return false;
        int i = FindState(state);
        if (i == mDef.mStateCount)
            return false;
        DeallocateIncomingShader();
        mLastStateIndex = mStateIndex;
        mFlags |= 4;
        mStateIndex = i;
        mIncomingId = mDef.mShaderIds[i];
        _shaderman.AddRefAsync(mIncomingId);
        return true;
    }
    return false;
}

// Takes another shader's textures as its own.
void ERShader::ChangeCurrentShader(ERShader *shader)
{
    if (!shader)
        return;
    if (mOriginal) {
        _shaderman.DelRef(mOriginal, 1);
        mOriginal = 0;
    }
    mOriginal = shader;
    mShader = 0;
    mTextures.SetSize(shader->mShader->mTextureCount, 0);
    mTextureIds.SetSize(GetShader()->mTextureCount, 0);
    for (u32 i = 0; i < GetShader()->mTextureCount; i++) {
        mTextures[i] = shader->mTextures[i];
        if (mTextures[i])
            mTextureIds[i] = mTextures[i]->field_0x8;
    }
    field_0x38 = shader->field_0x38;
    field_0x3c = shader->field_0x3c;
    field_0x40 = shader->field_0x40;
}
