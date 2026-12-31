// The instance map calls the iterators' out-of-line copies.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#define AMBIENTSCORE_INLINE inline
#include "base/core/EThreadMutex.h"
#include "common/EGlobal.h"
#include "common/EVec2Length.h"
#include "common/EVec3Length.h"
#include "engine/core/EApp.h"
#include "engine/core/EAudio.h"
#include "game/GameData.h"
#include "game/interactor/CameraManager.h"
#include "game/simulator/core/AmbientScorePlayer.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core/cAudioInfo.h"
#include "game/simulator/core2/HitMan.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/statemachine/ELiveMode.h"

// How much of a sound is left while the player's Sim talks to someone else. The game's value is
// 0.45.
extern f32 g_social_duck; // 0x492460
// How far in front of the camera its ear is, and how far below. Wii: g_cam_dist, g_cam_height.
extern f32 g_cam_height; // 0x492464
extern f32 g_cam_dist;   // 0x492468

// Wii: GetSurroundVol. Adds a sound's four speaker volumes, as the camera hears it. While the
// player's Sim is in a conversation (person data 0x15 has the other's ID), the sounds of anyone
// but those two are turned down.
int cBoxX::GetSurroundVol(EVec3 &position, f32 near, f32 far, int &a, int &b, int &c, int &d, int person)
{
    int heard = 0;
    a = 0;
    b = 0;
    c = 0;
    d = 0;
    if (_gd.mLoadInfo && _gd.mLoadInfo->field_0x20)
        return 0;
    if (near < 2.0f)
        near = 2.0f;
    if (far < near + 2.0f)
        far = near + 2.0f;
    ESimsCam *camera = _gd.GetPlayerCamera();
    if (camera) {
        EVec3 listener;
        EVec3 direction;
        GetListenerPosAndDir(camera, listener, direction);
        int va, vb, vc, vd;
        if (CalculateSurroundVol(listener, direction, position, near, far, va, vb, vc, vd)) {
            heard = 1;
            cXPerson *player = _globals.mPlayerPerson;
            int partner = 0;
            if (player)
                partner = player->GetPersonData(0x15);
            if (partner && partner != person && player->GetID() != person) {
                a += (int)(va * g_social_duck);
                b += (int)(vb * g_social_duck);
                c += (int)(vc * g_social_duck);
                d += (int)(vd * g_social_duck);
            } else {
                a += va;
                b += vb;
                c += vc;
                d += vd;
            }
        }
    }
    if (b > 0x400)
        b = 0x400;
    if (a > 0x400)
        a = 0x400;
    return heard;
}

// Wii: the overload for an ambient sound, heard by the score's first listener.
int cBoxX::GetSurroundVol(const AmbientScorePlayer *score, EVec3 &position, f32 near, f32 far, int &a, int &b,
                          int &c, int &d)
{
    int heard = 0;
    a = 0;
    b = 0;
    c = 0;
    d = 0;
    if (near < 1.0f)
        near = 1.0f;
    if (far < near + 1.0f)
        far = near + 1.0f;
    EVec3 listener = score->mListeners[0].mPosition;
    EVec3 direction = score->mListeners[0].mDirection;
    Normalize(direction);
    int va, vb, vc, vd;
    if (CalculateSurroundVol(listener, direction, position, near, far, va, vb, vc, vd)) {
        cXPerson *player = _globals.mPlayerPerson;
        int partner = 0;
        if (player)
            partner = player->GetPersonData(0x15);
        if (partner) {
            a += (int)(va * g_social_duck);
            b += (int)(vb * g_social_duck);
            c += (int)(vc * g_social_duck);
            d += (int)(vd * g_social_duck);
        } else {
            a += va;
            b += vb;
            c += vc;
            d += vd;
        }
        heard = 1;
    }
    if (b > 0x400)
        b = 0x400;
    if (a > 0x400)
        a = 0x400;
    return heard;
}

// Wii's name. The ear is in front of the camera, at the floor or above it.
void cBoxX::GetListenerPosAndDir(const ESimsCam *camera, EVec3 &position, EVec3 &direction)
{
    if (camera) {
        EVec3 facing = *camera->GetTarget() - *camera->GetEye();
        Normalize(facing);
        position = *camera->GetEye();
        direction = facing;
        position = *camera->GetEye() + facing * g_cam_dist;
        position.z -= g_cam_height;
        if (position.z < 0.0f)
            position.z = 0.0f;
    } else {
        position = EVec3(0.0f, 0.0f, 0.0f);
        direction = EVec3(0.0f, 1.0f, 0.0f);
    }
}

// Wii's name. The four speakers' volumes, 0 to 0x400: the distance sets how loud, and where the sound is
// around the listener how it is shared. False past twice the far range, or 12 past it if that is more.
int cBoxX::CalculateSurroundVol(const EVec3 &listener, const EVec3 &direction, const EVec3 &position,
                                f32 near, f32 far, int &a, int &b, int &c, int &d)
{
    d = 0;
    c = 0;
    a = 0;
    b = 0;
    if (near < 1.0f)
        near = 1.0f;
    if (far < near + 1.0f)
        far = near + 1.0f;
    EVec3 offset = position - listener;
    f32 distance = Mag(offset);
    f32 limit = far * 2.0f;
    if (limit < far + 12.0f)
        limit = far + 12.0f;
    if (distance >= limit)
        return 0;
    if (distance >= far) {
        d = 0;
        c = 0;
        b = 0;
        a = 0;
    } else if (distance <= 1.0f) {
        d = 0x400;
        c = 0x400;
        b = 0x400;
        a = 0x400;
    } else {
        f32 volume = 1.0f - (distance - near) / (far - near);
        if (volume > 1.0f)
            volume = 1.0f;
        if (volume >= 0.001f) {
            EVec2 facing(direction.x, direction.y);
            Normalize(facing);
            EVec2 local(offset.x * facing.y - offset.y * facing.x, offset.x * facing.x + offset.y * facing.y);
            Normalize(local);
            f32 right = 1.0f + local.x;
            if (right < 0.0f)
                right = 0.0f;
            f32 left = 1.0f - local.x;
            if (left < 0.0f)
                left = 0.0f;
            f32 front = 1.0f + local.y;
            if (front < 0.0f)
                front = 0.0f;
            f32 back = 1.0f - local.y;
            if (back < 0.0f)
                back = 0.0f;
            b += (int)(volume * (fastsqrtf(right * 0.5f) * 1024.0f));
            a += (int)(volume * (fastsqrtf(left * 0.5f) * 1024.0f));
            c += (int)(volume * (fastsqrtf(front * 0.5f) * 1024.0f));
            d += (int)(volume * (fastsqrtf(back * 0.5f) * 1024.0f));
        }
    }
    return 1;
}

// Wii's name. The volume alone, from the distance to the camera's ear, for a sound that is not panned.
int cBoxX::GetInstanceVolNoPan(int id, cTrack *track, int &volume)
{
    volume = 0;
    if (id <= 0) {
        volume = 0x400;
        return 0;
    }
    if (_gd.mLoadInfo && _gd.mLoadInfo->field_0x20)
        return 0;
    cAudioWorldCoord coord;
    if (!cAudioInfo::GetObjectPosition(id, coord))
        return 0;
    EVec3 position(coord.mX, coord.mY, 0.0f);
    f32 near = track->GetMinRange() * 0.25f;
    f32 far = track->GetMaxRange() * 0.25f;
    if (far <= near)
        far = near + 1.0f;
    if (near < 2.0f)
        near = 2.0f;
    if (far < near + 2.0f)
        far = near + 2.0f;
    ESimsCam *camera = _gd.GetPlayerCamera();
    if (camera) {
        EVec3 listener;
        EVec3 direction;
        GetListenerPosAndDir(camera, listener, direction);
        f32 distance = Mag(position - listener);
        if (distance < far * 2.0f) {
            f32 part = 1.0f;
            if (distance > near) {
                if (far <= near)
                    far = near + 1.0f;
                part = 1.0f - (distance - near) / (far - near);
            }
            cXPerson *player = _globals.mPlayerPerson;
            if (player && player->GetPersonData(0x15))
                part = part * g_social_duck * g_social_duck;
            if (part >= 0.001f)
                volume += (int)(part * 1024.0f);
        }
    }
    if (volume > 0x400)
        volume = 0x400;
    return 1;
}

// Wii's name. Two volumes to one and a pan, 0x200 in the middle. c and d are the front and the back: a sound
// behind the listener has its pan turned past the side.
static inline void ConvertSurroundToVolPanInline(int a, int b, int c, int d, int &volume, int &pan)
{
    if (a + b == 0) {
        volume = 0;
        pan = 0x200;
        return;
    }
    if (a >= b) {
        volume = a;
        pan = -(int)((1.0f - (f32)b / (f32)a) * 512.0f);
        if (c < d)
            pan = -0x400 - pan;
    } else {
        volume = b;
        pan = (int)((1.0f - (f32)a / (f32)b) * 512.0f);
        if (c < d)
            pan = 0x400 - pan;
    }
    pan += 0x200;
    if (volume > 0x400)
        volume = 0x400;
    if (volume < 0)
        volume = 0;
}

void cBoxX::ConvertSurroundToVolPan(int a, int b, int c, int d, int &volume, int &pan)
{
    ConvertSurroundToVolPanInline(a, b, c, d, volume, pan);
}

// Wii's name. Sets the volume and pan of a sound event that objects play. The music fades (control group 2)
// set their own.
void cBoxX::UpdateSndobVolPan(const InstanceMap::iterator &first, const InstanceMap::iterator &last)
{
    if (GetSoundPlayer()->GetGameMode() == 1) {
        ERSoundEvent *event = (*first).first;
        cTrack *track = g_pHitMan->GetSoundCache()->GetTrackObject(event, false);
        if (track) {
            int a, b, c, d;
            int volume, pan;
            GetSndobSurroundVols(event, a, b, c, d);
            ConvertSurroundToVolPanInline(a, b, c, d, volume, pan);
            if (!mModeManager.IsFadingMusic() || track->GetControlGroup() != 2) {
                track->SetVolume(volume);
                track->SetPan(pan);
            }
        }
    }
}

extern EMutex g_eventMutex; // 0x510768  Wii's name
extern int lSimSpeed;       // 0x492470  Wii: a static of cBoxX::Event's

// Wii's name. Everything the mixer is told goes through here: play a sound event from an object, stop them all,
// the pauses, the mode and the volumes, which are 0 to 10 outside and 0 to 0x400 inside.
int cBoxX::Event(int type, int a, int sourceID, ERSoundEvent *event, f32 b, bool c)
{
    EMutexLock lock(&g_eventMutex);
    if (b < 1.0f)
        b = _sysclock.GetSec();
    if (type == 0)
        return 1;
    if (!mInitialized && type != 0x22)
        return 1;
    if (_pApp->mMoviePlaying)
        return 1;
    if (!g_bBoxXIsInitted)
        return 0;
    g_pHitMan->GetSoundCache()->CleanupIdleTracks();
    g_pHitMan->GetSoundCache()->UpdateDuckingPriorities();
    if (type == 0x17) {
        if (sourceID == 0)
            return 0;
        KillSource(sourceID);
        return 1;
    }
    if (mModeManager.Mode() != 3) {
        int speed = GetSimulator()->GetSpeed();
        if (speed != lSimSpeed)
            lSimSpeed = speed;
    }
    switch (type) {
    case 0x1e:
        if (!event)
            return 1;
        KillSource(sourceID);
        // and plays it
    case 1: {
        if (!event)
            return 1;
        cTrack *track = g_pHitMan->GetSoundCache()->GetTrackObject(event, true);
        if (!track)
            break;
        if (track->GetControlGroup() == 2) {
            if (mMusicPauseCount)
                break;
        } else {
            bool busy = false;
            if (_globals.mPlayerPerson)
                busy = _globals.mPlayerPerson->GetPersonData(0x15) != 0;
            if (GetSimulator()->GetSpeed() && busy)
                return 1;
            if (track->GetControlGroup() == 1) {
                if (mSFXPauseCount)
                    break;
            } else if (track->GetControlGroup() == 3) {
                if (mSFXPauseCount)
                    break;
            } else {
                if (mSFXPauseCount)
                    break;
            }
        }
        if (!track->IsPlaying())
            mInstances.erase(event);
        if (track->GetArgsType() == 0 || sourceID == 0) {
            track->PlayPause(sourceID, 0x400, 0x200, b);
            track->Unpause();
        } else {
            AddToInstanceMap(event, sourceID);
            int left, right, front, back;
            int volume, pan;
            GetSndobSurroundVols(event, left, right, front, back);
            ConvertSurroundToVolPanInline(left, right, front, back, volume, pan);
            track->field_0x44 = c;
            track->PlayPause(sourceID, volume, pan, b);
            track->SetVolume(volume);
            track->SetPan(pan);
            track->Unpause();
        }
        break;
    }
    case 0x13:
        _pActualAudio->StopMusic();
        break;
    case 0x14:
        g_pHitMan->GetSoundCache()->KillAll();
        GetSoundPlayer()->KillAllEvent();
        mInstances.erase(mInstances.begin(), mInstances.end());
        if (mAmbientScore)
            mAmbientScore->Stop();
        UpdateAllSndobVolPan();
        break;
    case 0x15:
        Pause();
        break;
    case 0x16:
        Unpause();
        break;
    case 0x33:
        PauseMusic();
        break;
    case 0x34:
        UnpauseMusic();
        break;
    case 0x31:
        PauseSFX();
        break;
    case 0x32:
        UnpauseSFX();
        break;
    case 0x2f:
        PauseAmbient();
        break;
    case 0x30:
        UnpauseAmbient();
        break;
    case 0x22:
        mInitialized = a != 0;
        if (!mInitialized)
            g_pHitMan->GetSoundCache()->KillAll();
        break;
    case 0x24: {
        int mode = mModeManager.Mode();
        mModeManager.SetMode(a);
        SetAmbientScore(mode);
        break;
    }
    case 0x25: {
        int volume = a * 1024 / 10;
        g_pHitMan->ControlGroup(1)->SetVolume(volume);
        SetAmbientScoreVolume(volume);
        break;
    }
    case 0x26:
        g_pHitMan->ControlGroup(2)->SetVolume(a * 1024 / 10);
        _pActualAudio->SetMusicVolume(a * 0.1f);
        break;
    case 0x27:
        g_pHitMan->ControlGroup(3)->SetVolume(a * 1024 / 10);
        break;
    case 0x28:
        *(int *)a = g_pHitMan->ControlGroup(1)->Volume() * 10 / 1024;
        break;
    case 0x29:
        *(int *)a = g_pHitMan->ControlGroup(2)->Volume() * 10 / 1024;
        break;
    case 0x2a:
        *(int *)a = g_pHitMan->ControlGroup(3)->Volume() * 10 / 1024;
        break;
    case 0x2b: {
        int volume = a * 1024 / 10;
        g_pHitMan->ControlGroup(1)->SetVolume(volume);
        break;
    }
    case 0x2c:
        SetAmbientScoreVolume(a * 1024 / 10);
        break;
    case 0x2d:
        if (mAmbientScore)
            *(int *)a = mAmbientScore->GetVolume() * 10 / 1024;
        break;
    }
    UpdateAllSndobVolPan();
    return 1;
}
