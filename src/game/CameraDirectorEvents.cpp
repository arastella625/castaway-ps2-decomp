#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/resource/ERAnim.h"
#include "engine/resource/ResourceTArray.h"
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

// Runs the events of an animation from one point for some ticks, all that follow when ticks is
// below 0. Returns where it stopped: an event that asks for it stops the time there.
int CameraDirector::ProcessAnimEvents(const AnimRef *anim, int from, int ticks)
{
    int count = 0;
    ERAnim *resource = (ERAnim *)_animman.GetRef(*(u32 *)anim);
    TArray<EAnimNote, TArrayERAnimAllocator> notes;
    if (resource) {
        count = resource->mNotes.GetCount();
        notes = resource->mNotes;
    }
    int end = from + ticks;
    int stop = end;
    for (int i = 0; i < count; i++) {
        if ((int)notes[i].field_0x0 >= from && (ticks < 0 || (int)notes[i].field_0x0 < end)) {
            if (AnimEventHandler(anim, notes[i], i)) {
                if ((int)notes[i].field_0x0 < stop)
                    stop = notes[i].field_0x0;
            }
        }
    }
    return stop;
}
