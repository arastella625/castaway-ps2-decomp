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

void EShaderStateList::Deallocate()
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
        if (shader->mDef.mPasses.mData->field_0x8) {
            _shaderman.Free(shader->mDef.mPasses.mData->field_0x8);
            shader->mDef.mPasses.mData->field_0x8 = 0;
        }
        if (shader->mDef.mPasses.mData->field_0x4) {
            _shaderman.Free(shader->mDef.mPasses.mData->field_0x4);
            shader->mDef.mPasses.mData->field_0x4 = 0;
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

// Wii: _localizationShaders and its count, the shaders that take state 1 in a localized build.
extern u32 *_localizationShaders;     // 0x4A417C
extern u32 _localizationShadersCount; // 0x4A4180

void ERShader::AddRefSubResources()
{
    if ((mFlags >> 1) & 1) {
        bool localized = false;
        if (_localizationShaders) {
            u32 i;
            for (i = 0; i < _localizationShadersCount; i++) {
                if ((u32)field_0x8 == _localizationShaders[i])
                    break;
            }
            if (i != _localizationShadersCount) {
                mStateIndex = 1;
                localized = true;
            }
        }
        if (localized)
            SetCurrentShaderForState(mDef.mStates[mStateIndex]);
        else if (m_defaultState < mDef.mStateCount)
            SetCurrentShaderForState(mDef.mStates[m_defaultState]);
        else
            SetCurrentShaderForState(mDef.mStates[0]);
        AddToUpdateList();
        return;
    }
    EShader *shader = GetShader();
    bool extra;
    if ((mFlags >> 1) & 1)
        extra = false;
    else if (GetShader() && GetShader())
        extra = (GetShader()->mDef.mProperties >> 26) & 1;
    else
        extra = false;
    if (extra) {
        for (u8 i = 0; i < field_0x38; i++) {
            if (shader->mDef.mPasses.mData->field_0x4[i]) {
                field_0x3c[i] = (ERTexture *)_textureman.AddRef(field_0x40[i], 0, 0);
                if (field_0x3c[i])
                    GetShader()->SetMultiTexture(field_0x3c[i]->mTexture, i);
            }
        }
    } else {
        for (int i = 0; i < shader->mDef.mTextureCount; i++) {
            EShaderRenderPassDef *buffer = &shader->mDef.mPasses.mData[i];
            if (buffer->field_0x0) {
                mTextures[i] = (ERTexture *)_textureman.AddRef(mTextureIds[i], 0, 0);
                if (!mTextures[i]) {
                    EString message;
                    message.Format("Could not AddRef texture with id %d for pass %d!\n", mTextureIds[i], i);
                } else {
                    GetShader()->SetTexture(mTextures[i]->mTexture, i);
                }
            }
        }
    }
}

// AddRefSubResources without waiting: false, with nothing kept, while anything isn't loaded yet.
int ERShader::TryIncrementSubResources()
{
    if ((mFlags >> 1) & 1) {
        bool localized = false;
        if (_localizationShaders) {
            u32 i;
            for (i = 0; i < _localizationShadersCount; i++) {
                if ((u32)field_0x8 == _localizationShaders[i])
                    break;
            }
            if (i != _localizationShadersCount) {
                mStateIndex = 1;
                localized = true;
            }
        }
        u8 state;
        if (localized)
            state = mDef.mStates[mStateIndex];
        else if (m_defaultState < mDef.mStateCount)
            state = mDef.mStates[m_defaultState];
        else
            state = mDef.mStates[0];
        u32 id = GetMultiShaderStateID(state);
        EResource *resource = 0;
        if (!_shaderman.TryIncrementResource(id, &resource))
            return false;
        SetCurrentShaderForState(state);
        resource->DelRef();
        AddToUpdateList();
        return true;
    }
    EShader *shader = GetShader();
    bool extra;
    if ((mFlags >> 1) & 1)
        extra = false;
    else if (GetShader() && GetShader())
        extra = (GetShader()->mDef.mProperties >> 26) & 1;
    else
        extra = false;
    if (extra) {
        for (u8 i = 0; i < field_0x38; i++) {
            if (shader->mDef.mPasses.mData->field_0x4[i]) {
                if (!_textureman.TryIncrementResource(field_0x40[i], (EResource **)&field_0x3c[i])) {
                    for (int j = i - 1; j >= 0; j--) {
                        if (shader->mDef.mPasses.mData->field_0x4[j]) {
                            field_0x3c[j]->DelRef();
                            field_0x3c[j] = 0;
                        }
                    }
                    return false;
                }
            }
        }
        for (u8 i = 0; i < field_0x38; i++) {
            if (shader->mDef.mPasses.mData->field_0x4[i])
                GetShader()->SetMultiTexture(field_0x3c[i]->mTexture, i);
        }
    } else {
        for (int i = 0; i < shader->mDef.mTextureCount; i++) {
            EShaderRenderPassDef *buffer = &shader->mDef.mPasses.mData[i];
            if (buffer->field_0x0) {
                if (!_textureman.TryIncrementResource(mTextureIds[i], (EResource **)&mTextures[i])) {
                    for (int j = i - 1; j >= 0; j--) {
                        EShaderRenderPassDef *prev = &shader->mDef.mPasses.mData[j];
                        if (prev->field_0x0) {
                            mTextures[j]->DelRef();
                            mTextures[j] = 0;
                        }
                    }
                    return false;
                }
            }
        }
        for (int i = 0; i < shader->mDef.mTextureCount; i++) {
            EShaderRenderPassDef *buffer = &shader->mDef.mPasses.mData[i];
            if (buffer->field_0x0)
                GetShader()->SetTexture(mTextures[i]->mTexture, i);
        }
    }
    return true;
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
    mTextures.SetSize(shader->mShader->mDef.mTextureCount, 0);
    mTextureIds.SetSize(GetShader()->mDef.mTextureCount, 0);
    for (u32 i = 0; i < GetShader()->mDef.mTextureCount; i++) {
        mTextures[i] = shader->mTextures[i];
        if (mTextures[i])
            mTextureIds[i] = mTextures[i]->field_0x8;
    }
    field_0x38 = shader->field_0x38;
    field_0x3c = shader->field_0x3c;
    field_0x40 = shader->field_0x40;
}
