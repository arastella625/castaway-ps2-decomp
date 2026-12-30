#include "game/statemachine/LoadingScreenStateMachine.h"
#include "common/EGlobal.h"
#include "engine/effects/FrameEffectsManager.h"
#include "game/CameraDirector.h"
#include "game/NewUIStrings.h"

// The cases are in the order of their strings in the game's data, which is also the order
// of the code blocks.
const char *CLoadingScreen::ModeToText(eLoadingScreenMode mode)
{
    switch (mode) {
    case TO_MAIN:
        return "To Main";
    case TO_PRE_GAME:
        return "To Pre-game";
    case TO_CAS:
        return "To CAS";
    case TO_FREEPLAY:
        return "To Freeplay";
    case TO_CAF:
        return "To CAF";
    case TO_LOT:
        return "To Lot";
    case FROM_CAS:
        return "From CAS";
    case TO_LOT_WITH_IRIS:
        return "To Lot with Iris";
    case TO_MAIN_WITH_IRIS:
        return "To Main with Iris";
    }
    return "unknown";
}

// Wii: GetNewUIString("loading_please_wait", 0) and the conversion to characters; PS2 inlines
// both, and keeps the unused 0x808-byte buffer in the frame.
const u16 *CLoadingScreen::GetLoadString()
{
    return _globals.GetNewUIStringInline("loading_please_wait", 0);
}

inline void CLoadingScreen::InitAsync()
{
    mInitialized = 1;
    if (_globals.mCameraDirector) {
        FrameEffectsManager *manager = _globals.mCameraDirector->mFrameEffects;
        if (manager) {
            DepthOfField *effect = (DepthOfField *)manager->DepthOfFieldObject();
            if (effect && effect->GetEffectState() == 1) {
                DepthOfFieldSettings settings(0.3f);
                effect->SetTargetSettings(settings);
                effect->Enable(true);
            }
        }
    }
}

void CLoadingScreen::Update(float seconds)
{
    f32 fade = 0.005f;
    mPulseTimer += seconds;
    if (mPulseTimer > 0.75f) {
        mPulses[mPulse++] = 1.0f;
        mPulseTimer = 0.0f;
    }
    if (mPulse >= 14)
        mPulse = 0;
    for (int i = 0; i < 14; i++) {
        mPulses[i] -= fade;
        if (mPulses[i] < 0.0f)
            mPulses[i] = 0.0f;
    }
    mFrames++;
    switch (mLoadState) {
    case 0:
        InitAsync();
        mLoadState = 3;
        break;
    }
}
