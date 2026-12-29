#include "game/ui/core/UIButtonImages.h"
#include "engine/manager/EShaderManager.h"

void UIButtonImages::Startup()
{
    if (instance == 0) {
        instance = new UIButtonImages;
        instance->DefineIDs();
        instance->AddRefAll();
    }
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
