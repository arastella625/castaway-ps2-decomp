#include "engine/graphics/ERShader.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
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

inline bool ERShader::UseState(u8 state)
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

bool ERShader::SetCurrentShaderForState(u8 state)
{
    return UseState(state);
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

// Name ours. The size is an argument, or GCC would expand the memcpy.
static inline void CopyBytes(void *out, const char *data, int size)
{
    memcpy(out, data, size);
}

void ERShader::Load(EFile &file)
{
    Deallocate();
    EShaderDef def;
    DoLoad(file, def);
    if (((mFlags >> 1) & 1) == 0)
        mShader = _pGfx->CreateShader(def);
}

// A shader with several states: the states and the ids of their shaders, sorted by state. The
// definition comes from the shader of the first state in use.
void ERShader::DoLoadMultiShader(char *data, EShaderDef &def)
{
    mFlags |= 2;
    u8 kind;
    CopyBytes(&kind, data, sizeof(kind));
    data += sizeof(kind);
    mDef.mKind = kind;
    switch (mDef.mKind) {
    case 0:
        mFlags |= 0x10;
        break;
    case 1:
        mFlags |= 0x20;
        break;
    case 2:
        mFlags |= 0x40;
        break;
    }
    CopyBytes(&mDef.field_0x4, data, sizeof(mDef.field_0x4));
    data += sizeof(mDef.field_0x4);
    CopyBytes(&mDef.mStateCount, data, sizeof(mDef.mStateCount));
    data += sizeof(mDef.mStateCount);
    mDef.Allocate();
    for (int i = 0; i < mDef.mStateCount; i++) {
        CopyBytes(&mDef.mStates[i], data, sizeof(mDef.mStates[i]));
        data += sizeof(mDef.mStates[i]);
    }
    for (int i = 0; i < mDef.mStateCount; i++) {
        CopyBytes(&mDef.mShaderIds[i], data, sizeof(mDef.mShaderIds[i]));
        data += sizeof(mDef.mShaderIds[i]);
    }
    if (mDef.mStateCount) {
        for (int i = 0; i < mDef.mStateCount - 1; i++) {
            for (int j = i + 1; j < mDef.mStateCount; j++) {
                if (mDef.mStates[i] > mDef.mStates[j]) {
                    u8 state = mDef.mStates[i];
                    u32 id = mDef.mShaderIds[i];
                    mDef.mStates[i] = mDef.mStates[j];
                    mDef.mShaderIds[i] = mDef.mShaderIds[j];
                    mDef.mStates[j] = state;
                    mDef.mShaderIds[j] = id;
                }
            }
        }
    }
    if (mDef.mStateCount) {
        if (_localizationShaders) {
            u32 i;
            for (i = 0; i < _localizationShadersCount; i++) {
                if (field_0x8 == _localizationShaders[i])
                    break;
            }
            if (i == _localizationShadersCount)
                SetCurrentShaderForState(mDef.mStates[0]);
            else
                SetCurrentShaderForState(mDef.mStates[1]);
        } else if (m_defaultState < mDef.mStateCount) {
            SetCurrentShaderForState(mDef.mStates[m_defaultState]);
        } else {
            SetCurrentShaderForState(mDef.mStates[0]);
        }
        def = GetShader()->mDef;
    }
    AddToUpdateList();
}

// 'SHDR', versions 22 to 25.
void ERShader::DoLoad(EFile &file, EShaderDef &def)
{
    EDataHeader header;
    bool multi = false;
    u32 id;

    header.Read(file, 0x53484452, 0x16, 0x19);
    field_0x10_a = header.field_0x10;
    header.GetName();
    switch (header.field_0xc) {
    case 0:
        break;
    case 1:
        multi = true;
        break;
    }
    if (header.field_0x4 != _shaderVersion)
        _shaderVersion = header.field_0x4;

    char *block = (char *)MainHeap()->MallocWrapper(header.field_0x10, 0);
    file.Read(block, header.field_0x10);
    char *data = block;
    if (multi) {
        DoLoadMultiShader(data, def);
        MainHeap()->Free(data);
        return;
    }

    mFlags &= ~2u;
    if (header.field_0x4 >= 0x17)
        data = CopyShedData(def, data);

    // Before version 25 the five bits meant something else.
    if (_shaderVersion < 0x19) {
        u32 bits = def.mProperties & 0x3E00;
        if (!bits)
            def.mProperties |= 0x2000;
        else if (bits & 0x200)
            def.mProperties = (def.mProperties & ~0x200u) | 0x400;
        else if (bits & 0x400)
            def.mProperties = (def.mProperties & ~0x400u) | 0x800;
        else if (bits & 0x800)
            def.mProperties = (def.mProperties & ~0x800u) | 0x1000;
        else if (bits & 0x1000)
            def.mProperties = (def.mProperties & ~0x1000u) | 0x4000;
        else if (bits & 0x2000)
            def.mProperties = (def.mProperties & ~0x2000u) | 0x200;
    }
    if (!(def.mProperties & 0x7E00))
        def.mProperties |= 0x2000;

    mTextures.SetSize(def.mTextureCount, 0);
    mTextureIds.SetSize(def.mTextureCount, 0);
    for (int i = 0; i < def.mTextureCount; i++) {
        mTextures[i] = 0;
        mTextureIds[i] = 0;
    }
    for (int i = 0; i < def.mTextureCount; i++) {
        EShaderRenderPassDef &pass = def.mPasses[i];
        if (!(pass.field_0xc & 0x40)) {
            pass.field_0xf = 0x2A;
        } else if (pass.field_0xf == 0x68) {
            if (pass.field_0x18 > 0x7F)
                pass.field_0x18 = 0x7F;
        }
    }

    // The file has a texture id where the definition wants a pointer. The ids move to this
    // resource and a 1 stays behind for each texture there is.
    if (header.field_0x4 >= 0x14 && (def.mProperties & 0x4000000)) {
        EShaderRenderPassDef *first = &def.mPasses[0];
        int count = first->field_0x1c;
        if (count > 0) {
            int size = count * 4;
            first->field_0x4 = (void **)_shaderman.Alloc(size, 8);
            memcpy(def.mPasses[0].field_0x4, data, size);
            data += size;
            field_0x3c = (ERTexture **)_shaderman.Alloc(size, 8);
            memset(field_0x3c, 0, size);
            field_0x40 = (u32 *)_shaderman.Alloc(size, 8);
            memset(field_0x40, 0, size);
            field_0x38 = count;
        }
        EShaderRenderPassDef *pass = &def.mPasses[0];
        for (int i = 0; i < count; i++) {
            id = (u32)pass->field_0x4[i];
            if (id) {
                field_0x40[i] = id;
                pass->field_0x4[i] = (void *)1;
            } else {
                pass->field_0x4[i] = 0;
            }
        }
        EShaderRenderPassDef *framed = &def.mPasses[0];
        if (framed->mFrameCount) {
            framed->field_0x8 = (u8 *)_shaderman.Alloc(framed->mFrameCount, 8);
            memcpy(def.mPasses[0].field_0x8, data, def.mPasses[0].mFrameCount);
        }
    } else {
        for (int i = 0; i < def.mTextureCount; i++) {
            EShaderRenderPassDef &pass = def.mPasses[i];
            id = pass.field_0x0;
            if (id) {
                mTextureIds[i] = id;
                pass.field_0x0 = 1;
            } else {
                pass.field_0x0 = 0;
            }
        }
    }
    MainHeap()->Free(block);
    // Dead stores, but they show: with data used after block, GCC passes data's own register to
    // the calls above.
    data = block = 0;

    bool environment = false;
    for (int i = 0; i < def.mTextureCount; i++) {
        EShaderRenderPassDef &pass = def.mPasses[i];
        if (pass.field_0x1a == 0) {
            if (i == 1)
                pass.field_0x1a = 5;
        }
        if (pass.field_0x1a == 1)
            pass.field_0x1a = 6;
        if (def.mPasses[i].mScroll.x != 0.0f || def.mPasses[i].mScroll.y != 0.0f) {
            def.mProperties |= 0x80000000;
            pass.mFlags |= 0x40;
            if (pass.field_0x1a == 0)
                pass.field_0x1a = 5;
            else if (pass.field_0x1a == 1)
                pass.field_0x1a = 6;
        }
        if (pass.field_0x1a >= 4 && pass.field_0x1a <= 6)
            environment = true;
    }
    if (environment)
        def.mProperties |= 0x8000000;

    if (def.mProperties & 0x4000000) {
        for (u8 i = 0; i < field_0x38; i++) {
            if (def.mPasses[0].field_0x4[i]) {
                field_0x3c[i] = (ERTexture *)_textureman.AddRef(field_0x40[i], 0, 0);
                if (field_0x3c[i])
                    def.mPasses[0].field_0x4[i] = field_0x3c[i]->mTexture;
            }
        }
    } else {
        for (int i = 0; i < def.mTextureCount; i++) {
            if (def.mPasses[i].field_0x0) {
                mTextures[i] = (ERTexture *)_textureman.AddRef(mTextureIds[i], 0, 0);
                if (mTextures[i])
                    def.mPasses[i].field_0x0 = (u32)mTextures[i]->mTexture;
                else
                    def.mPasses[i].field_0x0 = 0;
            }
        }
    }
}

// Wii: the definition field by field, as the file packs it. The first pass's two pointers are
// left for DoLoad.
char *ERShader::CopyShedData(EShaderDef &def, char *data)
{
    u8 unused[0xC];
    u32 unused2;

    CopyBytes(&def.mTextureCount, data, sizeof(def.mTextureCount));
    data += sizeof(def.mTextureCount);
    CopyBytes(&def.mSortOffset, data, sizeof(def.mSortOffset));
    data += sizeof(def.mSortOffset);
    CopyBytes(&def.mProperties, data, sizeof(def.mProperties));
    data += sizeof(def.mProperties);
    CopyBytes(&def.field_0x8, data, sizeof(def.field_0x8));
    data += sizeof(def.field_0x8);
    CopyBytes(&def.mMaterial.field_0x0, data, 0x10);
    CopyBytes(&def.mMaterial.field_0x10, data + 0x10, 0x10);
    CopyBytes(&unused, data + 0x20, 0xC);
    CopyBytes(&unused2, data + 0x2C, 4);
    data += 0x30;
    def.mPasses.SetSize(def.mTextureCount, 0);
    for (u32 i = 0; i < def.mTextureCount; i++) {
        CopyBytes(&def.mPasses[i].field_0x0, data, sizeof(def.mPasses[i].field_0x0));
        data += sizeof(def.mPasses[i].field_0x0);
        CopyBytes(&def.mPasses[i].field_0xc, data, sizeof(def.mPasses[i].field_0xc));
        data += sizeof(def.mPasses[i].field_0xc);
        CopyBytes(&def.mPasses[i].mFlags, data, sizeof(def.mPasses[i].mFlags));
        data += sizeof(def.mPasses[i].mFlags);
        CopyBytes(&def.mPasses[i].mAlphaTestThreshold, data, sizeof(def.mPasses[i].mAlphaTestThreshold));
        data += sizeof(def.mPasses[i].mAlphaTestThreshold);
        CopyBytes(&def.mPasses[i].field_0x14, data, sizeof(def.mPasses[i].field_0x14));
        data += sizeof(def.mPasses[i].field_0x14);
        CopyBytes(&def.mPasses[i].field_0xf, data, sizeof(def.mPasses[i].field_0xf));
        data += sizeof(def.mPasses[i].field_0xf);
        CopyBytes(&def.mPasses[i].field_0x18, data, sizeof(def.mPasses[i].field_0x18));
        data += sizeof(def.mPasses[i].field_0x18);
        CopyBytes(&def.mPasses[i].field_0x19, data, sizeof(def.mPasses[i].field_0x19));
        data += sizeof(def.mPasses[i].field_0x19);
        CopyBytes(&def.mPasses[i].field_0x1a, data, sizeof(def.mPasses[i].field_0x1a));
        data += sizeof(def.mPasses[i].field_0x1a);
        CopyBytes(&def.mPasses[i].field_0x1b, data, sizeof(def.mPasses[i].field_0x1b));
        data += sizeof(def.mPasses[i].field_0x1b);
        CopyBytes(&def.mPasses[i].field_0x1c, data, sizeof(def.mPasses[i].field_0x1c));
        data += sizeof(def.mPasses[i].field_0x1c);
        CopyBytes(&def.mPasses[i].mFrameTicks, data, sizeof(def.mPasses[i].mFrameTicks));
        data += sizeof(def.mPasses[i].mFrameTicks);
        CopyBytes(&def.mPasses[i].mFrameCount, data, sizeof(def.mPasses[i].mFrameCount));
        data += sizeof(def.mPasses[i].mFrameCount);
        CopyBytes(&def.mPasses[i].mScroll, data, sizeof(def.mPasses[i].mScroll));
        data += sizeof(def.mPasses[i].mScroll);
        CopyBytes(&def.mPasses[i].field_0x28, data, sizeof(def.mPasses[i].field_0x28));
        data += sizeof(def.mPasses[i].field_0x28);
        CopyBytes(&def.mPasses[i].field_0x30, data, sizeof(def.mPasses[i].field_0x30));
        data += sizeof(def.mPasses[i].field_0x30);
        def.mPasses[i].field_0x4 = 0;
        def.mPasses[i].field_0x8 = 0;
    }
    return data;
}

void ERShader::SetDayNightShaderToClosestTime(int hour, int minute)
{
    u8 time = hour * 4 + minute / 15;
    int last = 0;
    int i;
    for (i = 0; i < mDef.mStateCount; i++) {
        if (mDef.mStates[i] <= time)
            last = i;
        else
            break;
    }
    if (i != mDef.mStateCount)
        UseState(mDef.mStates[last]);
}

bool ERShader::HasCommonTexture(ERShader *a, ERShader *b)
{
    if (!a || !b)
        return false;
    if (b->HasExtraTextures())
        return false;
    u8 passes = a->GetShader()->mDef.mTextureCount;
    if (passes != b->GetShader()->mDef.mTextureCount)
        return false;
    u8 count = a->GetShader()->mDef.mTextureCount;
    for (u32 i = 0; i < count; i++) {
        if (a->mTextureIds[i] != b->mTextureIds[i])
            return false;
    }
    return true;
}

#ifdef NON_MATCHING
// SwapTexture: 99 of the game's 104 words line up, and ReplaceTexture differs at the same place. The game
// tests bit 1 of mFlags again inside HasExtraTextures, from the register that still holds mFlags; ours
// knows the answer from the first test and drops it. Tried: if/else for the early return, a switch, a
// do-while around the first test, and the first test in an inline accessor (with an if, a ternary or a
// local), which brings back the second branch but not the second shift.
void ERShader::ReplaceTexture(ERTexture *texture, int index)
{
    if ((mFlags >> 1) & 1) {
        mOriginal->ReplaceTexture(texture, index);
        return;
    }
    if (HasExtraTextures())
        return;
    if (mTextures[index] && mTextureIds[index]) {
        mTextures[index]->DelRef();
        mTextures[index] = 0;
    }
    mTextures[index] = texture;
    mTextures[index]->AddRef();
    mTextureIds[index] = mTextures[index]->field_0x8;
    GetShader()->SetTexture(texture->mTexture, index);
}

void ERShader::SwapTexture(ERTexture *texture, int index)
{
    if ((mFlags >> 1) & 1) {
        mOriginal->SwapTexture(texture, index);
        return;
    }
    if (HasExtraTextures())
        return;
    if (mTextures[index])
        mTextures[index]->DelRef();
    mTextures[index] = texture;
    mTextureIds[index] = mTextures[index]->field_0x8;
    GetShader()->SetTexture(texture->mTexture, index);
}
#endif
