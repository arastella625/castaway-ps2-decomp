#include "game/ui/core/UIButtonImages.h"
#include "common/ERQuickdata.h"
#include "engine/manager/EShaderManager.h"

inline void UIButtonImages::StartupInline()
{
    if (instance == 0) {
        instance = new UIButtonImages;
        instance->DefineIDs();
        instance->AddRefAll();
    }
}

void UIButtonImages::Startup()
{
    StartupInline();
}

void UIButtonImages::Shutdown()
{
    if (instance) {
        instance->DelRefAll();
        delete instance;
        instance = 0;
    }
}

UIButtonImages::UIButtonImages()
{
    for (int i = 0; i < 35; i++) {
        mShaders[i] = 0;
        mMinSizes[i] = 28.0f;
    }
    mReferenced = 0;
    mPlatform = 0;
    mMinSizes[5] = 48.0f;
    mMinSizes[8] = 48.0f;
    mMinSizes[13] = 48.0f;
}

void UIButtonImages::AddRefAll()
{
    for (int i = 0; i < 35; i++)
        _shaderman.AddRefAsync(mShaderIds[i]);
    mReferenced = 1;
}

void UIButtonImages::DelRefAll()
{
    for (int i = 0; i < 35; i++)
        _shaderman.DelRefAsync(mShaderIds[i], 1);
    mReferenced = 0;
}

EResource *UIButtonImages::GetButtonShader(int button)
{
    if (instance == 0)
        return 0;
    if (instance->mShaders[button] == 0)
        instance->mShaders[button] = _shaderman.GetRef(instance->mShaderIds[button]);
    return instance->mShaders[button];
}

f32 UIButtonImages::GetButtonMinSize(int button)
{
    return instance ? instance->mMinSizes[button] : 0.0f;
}

UIButtonImages::~UIButtonImages()
{
}

// The shader ids of each platform's buttons; the empty shader for the rest.
void UIButtonImages::DefineIDs()
{
    if (mPlatform == 3) {
        mShaderIds[0] = 0x875049C1;
        mShaderIds[1] = 0x1E59187B;
        mShaderIds[2] = 0x31327DCF;
        mShaderIds[3] = 0x6021089A;
        mShaderIds[4] = 0x81F45D63;
        mShaderIds[5] = 0xD6BE9E96;
        mShaderIds[6] = 0xE33BE101;
        mShaderIds[7] = 0x943CD197;
        mShaderIds[8] = 0x0D35802D;
        mShaderIds[9] = 0x943CD197;
        mShaderIds[10] = 0x943CD197;
        mShaderIds[11] = 0xF9E1357C;
        mShaderIds[12] = 0x03EE081F;
        mShaderIds[13] = 0x0D35802D;
        mShaderIds[14] = 0x0D35802D;
        for (int i = 15; i < 35; i++)
            mShaderIds[i] = 0x9F93FF74;
    } else if (mPlatform == 2) {
        mShaderIds[0] = 0x4F5D9740;
        mShaderIds[1] = 0xD654C6FA;
        mShaderIds[2] = 0xB0CF989C;
        mShaderIds[3] = 0xE1DCEDC9;
        mShaderIds[4] = 0x0009B830;
        mShaderIds[5] = 0x57437BC5;
        mShaderIds[6] = 0x2B363F80;
        mShaderIds[7] = 0x5C310F16;
        mShaderIds[8] = 0x642B7D1C;
        mShaderIds[9] = 0x642B7D1C;
        mShaderIds[10] = 0x761AA830;
        mShaderIds[11] = 0x31ECEBFD;
        mShaderIds[12] = 0xCBE3D69E;
        mShaderIds[13] = 0x7BDA0441;
        mShaderIds[14] = 0x7BDA0441;
        for (int i = 15; i < 35; i++)
            mShaderIds[i] = 0x9F93FF74;
        LocalizeXBoxImages();
    } else if (mPlatform == 1) {
        mShaderIds[0] = 0xC45A417B;
        mShaderIds[1] = 0xC1D9C5ED;
        mShaderIds[2] = 0x0BEC386F;
        mShaderIds[3] = 0x5AFF4D3A;
        mShaderIds[4] = 0xBB2A18C3;
        mShaderIds[5] = 0xEC60DB36;
        mShaderIds[6] = 0x2CCF500A;
        mShaderIds[7] = 0x8B8CC935;
        mShaderIds[8] = 0xAD8C0AEE;
        mShaderIds[9] = 0xD5C24376;
        mShaderIds[10] = 0x01837CA9;
        mShaderIds[11] = 0x4CCB12CC;
        mShaderIds[12] = 0x988A2D13;
        mShaderIds[13] = 0xAD8C0AEE;
        mShaderIds[14] = 0xD5C24376;
        for (int i = 15; i < 35; i++)
            mShaderIds[i] = 0x9F93FF74;
    } else {
        mShaderIds[0] = 0xC1D9C5ED;
        mShaderIds[1] = 0x2CCF500A;
        mShaderIds[2] = 0x0BEC386F;
        mShaderIds[3] = 0x5AFF4D3A;
        mShaderIds[4] = 0xBB2A18C3;
        mShaderIds[5] = 0xEC60DB36;
        mShaderIds[6] = 0x8B8CC935;
        mShaderIds[7] = 0xC45A417B;
        mShaderIds[8] = 0xAD8C0AEE;
        mShaderIds[9] = 0xD5C24376;
        mShaderIds[10] = 0x01837CA9;
        mShaderIds[11] = 0x4CCB12CC;
        mShaderIds[12] = 0x988A2D13;
        mShaderIds[13] = 0xAD8C0AEE;
        mShaderIds[14] = 0xD5C24376;
        for (int i = 15; i < 35; i++)
            mShaderIds[i] = 0x9F93FF74;
        LocalizePS2Images();
    }
}

// Four of the Xbox's pictures have words on them.
void UIButtonImages::LocalizeXBoxImages()
{
    StartupInline();
    if (instance->mPlatform == 2) {
        if (instance->mReferenced) {
            _shaderman.DelRefAsync(instance->mShaderIds[2], 1);
            _shaderman.DelRefAsync(instance->mShaderIds[4], 1);
            _shaderman.DelRefAsync(instance->mShaderIds[11], 1);
            _shaderman.DelRefAsync(instance->mShaderIds[12], 1);
        }
        switch (_quickdataman.GetCurrentLanguage()) {
        case 2:
            instance->mShaderIds[2] = 0xB762E9F8;
            instance->mShaderIds[4] = 0x17B7DBA9;
            instance->mShaderIds[11] = 0x028812BB;
            instance->mShaderIds[12] = 0x9B814301;
            break;
        case 4:
            instance->mShaderIds[2] = 0xADB83D85;
            instance->mShaderIds[4] = 0x17B7DBA9;
            instance->mShaderIds[11] = 0x1852C6C6;
            instance->mShaderIds[12] = 0x9B814301;
            break;
        case 5:
            instance->mShaderIds[2] = 0x50DAC4FF;
            instance->mShaderIds[4] = 0x17B7DBA9;
            instance->mShaderIds[11] = 0xE5303FBC;
            instance->mShaderIds[12] = 0x9B814301;
            break;
        case 8:
            instance->mShaderIds[2] = 0xDDD2C90A;
            instance->mShaderIds[4] = 0x1E019782;
            instance->mShaderIds[11] = 0x68383249;
            instance->mShaderIds[12] = 0x92370F2A;
            break;
        default:
            instance->mShaderIds[2] = 0xB0CF989C;
            instance->mShaderIds[4] = 0x0009B830;
            instance->mShaderIds[11] = 0x31ECEBFD;
            instance->mShaderIds[12] = 0xCBE3D69E;
            break;
        }
        if (instance->mReferenced) {
            _shaderman.AddRefAsync(instance->mShaderIds[2]);
            _shaderman.AddRefAsync(instance->mShaderIds[4]);
            _shaderman.AddRefAsync(instance->mShaderIds[11]);
            _shaderman.AddRefAsync(instance->mShaderIds[12]);
        }
    }
}

// The same for two of the PS2's, which differ in one language.
void UIButtonImages::LocalizePS2Images()
{
    StartupInline();
    if (instance->mPlatform == 0) {
        if (instance->mReferenced) {
            _shaderman.DelRefAsync(instance->mShaderIds[2], 1);
            _shaderman.DelRefAsync(instance->mShaderIds[4], 1);
        }
        if (_quickdataman.GetCurrentLanguage() == 2) {
            instance->mShaderIds[2] = 0x5E25434D;
            instance->mShaderIds[4] = 0xFEF0711C;
        } else {
            instance->mShaderIds[2] = 0x0BEC386F;
            instance->mShaderIds[4] = 0xBB2A18C3;
        }
        if (instance->mReferenced) {
            _shaderman.AddRefAsync(instance->mShaderIds[2]);
            _shaderman.AddRefAsync(instance->mShaderIds[4]);
        }
    }
}
