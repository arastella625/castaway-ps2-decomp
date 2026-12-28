#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/resource/ERAnim.h"
#include "game/CameraDirector.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/statemachine/LoadingScreenStateMachine.h"

// Wii's names, in game/unity.
void HandleBloomEvent(const EAnimNote &note, FrameEffectsManager *effects);         // 0x2FCB98
void HandleMotionBlurEvent(const EAnimNote &note, FrameEffectsManager *effects);    // 0x2FCE50
void HandleDepthOfFieldEvent(const EAnimNote &note, FrameEffectsManager *effects);  // 0x2FD008

int CameraDirector::AnimEventHandler(const AnimRef *, const EAnimNote &note, int)
{
    switch (note.mType) {
    case 13:
        if (mCamera && _globals.mPlayerPerson)
            HandleBloomEvent(note, _globals.mCameraDirector->GetFrameEffectsManager());
        break;
    case 14:
        if (mCamera && _globals.mPlayerPerson)
            HandleMotionBlurEvent(note, _globals.mCameraDirector->GetFrameEffectsManager());
        break;
    case 15:
        if (mCamera && _globals.mPlayerPerson)
            HandleDepthOfFieldEvent(note, _globals.mCameraDirector->GetFrameEffectsManager());
        break;
    case 5:
        Globs::pSound->PlayBySource(note.mName.c_str(), 0, -400, 0);
        break;
    case 6:
        switch (AtoI(note.mName.c_str())) {
        case 0x65:
        case 0x66:
        case 0x67:
            _globals.mTransitionLot = -1;
            break;
        case 0x68:
        case 0x69:
            LoadingScreenStateMachine::StartingLoad((CLoadingScreen::eLoadingScreenMode)3);
            break;
        }
        break;
    }
    return 0;
}
