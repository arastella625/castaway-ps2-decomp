// The instance map calls the iterators' out-of-line copies.
#define EASTL_TREE_ITERATOR_OUT_OF_LINE
#define AMBIENTSCORE_INLINE inline
#include "game/simulator/core/SoundPlayer.h"

#include "common/EGlobal.h"
#include "common/StringFunctions.h"
#include "engine/core/EAudio.h"
#include "common/ERQuickdata.h"
#include "game/EHouse.h"
#include "game/simulator/core/AmbientScorePlayer.h"
#include "game/simulator/core2/HitMan.h"
#include "game/GameData.h"
#include "game/statemachine/ELiveMode.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/cAudioInfo.h"
#include "game/simulator/core2/cXPerson.h"

// Wii: what a sound's script asks of the object that plays it; cHitMan calls it back.
bool BoxxGlobalGetSourceParamValue(int source, int param, int *value); // 0x246928

// 0x1E9330. Wii: Init.
int cBoxX::Init()
{
    mQuickdata = (EResource *)_quickdataman.AddRef(0x0C33DB41, 0, 0);
    g_pHitMan = new cHitMan;
    g_pHitMan->Init();
    LoadQdataTables();
    g_pHitMan->RegisterSourceDataRequestHandler(BoxxGlobalGetSourceParamValue);
    mAmbientScore = new AmbientScorePlayer;
    mTimer = (cHitTimer *)::operator new(sizeof(cHitTimer));
    mTimer->Init();
    mTimer->Start();
    mInitialized = true;
    g_bBoxXIsInitted = true;
    return 1;
}

// 0x1E9440. Wii: Shutdown.
int cBoxX::Shutdown()
{
    if (mAmbientScore) {
        mAmbientScore->Shutdown();
        delete mAmbientScore;
        mAmbientScore = 0;
    }
    if (g_pHitMan) {
        g_pHitMan->Shutdown();
        delete g_pHitMan;
        g_pHitMan = 0;
    }
    if (mTimer) {
        mTimer->Stop();
        mTimer->Shutdown();
        delete mTimer;
        mTimer = 0;
    }
    g_bBoxXIsInitted = false;
    return 1;
}

// 0x1EB168. Wii: CheckForTooManySounds. With 24 tracks or more, the quietest one stops; music
// (group 2) and tracks whose sample is still loading don't count.
void cBoxX::CheckForTooManySounds()
{
    if (g_pHitMan->NumActiveTracks() >= 24) {
        typedef eastl::list<cTrack *, eastl::allocator> TrackList;
        TrackList *tracks = g_pHitMan->ActiveTrackList();
        cTrack *quietest = 0;
        TrackList::iterator i;
        int lowest = 0x400;
        TrackList::iterator end = tracks->end();
        for (i = tracks->begin(); i != end; ++i) {
            cTrack *track = *i;
            if (g_pHitMan->GetSoundCache()->IsInMemory(track) && track->GetControlGroup() != 2) {
                int volume = track->CalculateCurrentVolume();
                if (volume < lowest) {
                    lowest = volume;
                    quietest = track;
                }
            }
        }
        if (quietest)
            quietest->Stop();
    }
}

// 0x1EB850. Wii: UnpauseAmbient.
void cBoxX::UnpauseAmbient()
{
    if (mAmbientPauseCount)
        --mAmbientPauseCount;
    if (mAmbientPauseCount == 0 && mAmbientScore)
        mAmbientScore->SetPause(false);
}

// 0x246B18. Wii: UpdateSndobVolPan. A sound event that no object plays any more stops.
void cBoxX::UpdateSndobVolPan(ERSoundEvent *event)
{
    InstanceMap::iterator first = mInstances.lower_bound(event);
    InstanceMap::iterator last = mInstances.upper_bound(event);
    if (first == last) {
        cTrack *track = g_pHitMan->GetSoundCache()->GetTrackObject(event, false);
        if (track)
            track->Stop();
    } else {
        UpdateSndobVolPan(first, last);
    }
}

// 0x246BD0. Wii: Pause.
void cBoxX::Pause()
{
    PauseAmbient();
    PauseSFX();
    PauseMusic();
}

// 0x246C08. Wii: Unpause.
void cBoxX::Unpause()
{
    UnpauseAmbient();
    UnpauseSFX();
    UnpauseMusic();
}

// 0x246C40. Wii: PauseSFX. Control groups 0, 1 (effects) and 3 (voices).
void cBoxX::PauseSFX()
{
    ++mSFXPauseCount;
    g_pHitMan->GetSoundCache()->PauseGroup(0);
    g_pHitMan->GetSoundCache()->PauseGroup(1);
    g_pHitMan->GetSoundCache()->PauseGroup(3);
    g_pHitMan->DuckMapRemoveAll();
}

// 0x246CA8. Wii: UnpauseSFX.
void cBoxX::UnpauseSFX()
{
    if (mSFXPauseCount)
        --mSFXPauseCount;
    if (mSFXPauseCount == 0) {
        g_pHitMan->GetSoundCache()->UnpauseGroup(0);
        g_pHitMan->GetSoundCache()->UnpauseGroup(1);
        g_pHitMan->GetSoundCache()->UnpauseGroup(3);
    }
}

// 0x246D10. Wii: PauseAmbient.
void cBoxX::PauseAmbient()
{
    ++mAmbientPauseCount;
    if (mAmbientScore)
        mAmbientScore->SetPause(true);
}

// 0x246DB0. Wii: PauseMusic.
void cBoxX::PauseMusic()
{
    ++mMusicPauseCount;
    g_pHitMan->GetSoundCache()->PauseGroup(2);
    mModeManager.Pause();
}

// 0x246DF8. Wii: UnpauseMusic.
void cBoxX::UnpauseMusic()
{
    if (mMusicPauseCount)
        --mMusicPauseCount;
    if (mMusicPauseCount == 0) {
        g_pHitMan->GetSoundCache()->UnpauseGroup(2);
        mModeManager.Unpause();
    }
}

// 0x246968. Wii: the destructor.
cBoxX::~cBoxX()
{
    g_bBoxXIsInitted = false;
    if (mQuickdata) {
        mQuickdata->DelRef();
        mQuickdata = 0;
    }
}

// 0x2469E0. Wii: LoadQdataTables, empty there too.
void cBoxX::LoadQdataTables()
{
}

// 0x1EACB0. Wii: SetAmbientScore. Called with the sound mode about to be set, while the mode
// manager still has the old one: leaving live mode pauses the island's ambient sounds or lets
// them go, and coming back starts the lot's own score.
void cBoxX::SetAmbientScore(int mode)
{
    if (mode == mModeManager.Mode())
        return;
    switch (mModeManager.Mode()) {
    case 1:
        if (mode == 5) {
            UnpauseAmbient();
        } else if (_globals.mHouse && mAmbientScore) {
            char name[0x20];
            Sprintf(name, "score%d", _globals.mHouse->GetLotNum());
            mAmbientScore->Load(name);
            mAmbientScore->Start();
            mAmbientScore->SetPause(mAmbientPauseCount != 0);
        }
        break;
    case 5:
        if (mode == 1 || mode == 4)
            PauseAmbient();
        break;
    case 4:
        if (mode == 5)
            UnpauseAmbient();
        break;
    default:
        if (mAmbientScore)
            mAmbientScore->Shutdown();
        break;
    }
}

// 0x1EAF08. Wii: AddToInstanceMap. The same object isn't listed twice for one sound event.
void cBoxX::AddToInstanceMap(ERSoundEvent *event, int source)
{
    if (FindSndobInstancePair(event, source) == mInstances.end()) {
        eastl::pair<ERSoundEvent *, int> instance(event, source);
        mInstances.insert(InstanceMap::value_type(instance.first, instance.second));
    }
}

// 0x1EB028. Wii: UpdateAllSndobVolPan. In live mode, the volume and pan of each sound event from
// all the objects that play it; the map keeps an event's objects together.
void cBoxX::UpdateAllSndobVolPan()
{
    if (GetSoundPlayer()->GetGameMode() == 1) {
        InstanceMap::iterator begin = mInstances.begin();
        InstanceMap::iterator end = mInstances.end();
        if (begin == end)
            return;
        InstanceMap::iterator first(begin);
        InstanceMap::iterator last(first);
        last++;
        while (first != end) {
            while ((*last).first == (*first).first && last != end)
                last++;
            UpdateSndobVolPan(first, last);
            first = last;
        }
    }
    CheckForTooManySounds();
}

// 0x1EB280. Wii: KillSource. An object that goes away leaves the instance map, and its queued
// events go with it.
void cBoxX::KillSource(int source)
{
    InstanceMap::iterator begin = mInstances.begin();
    InstanceMap::iterator end = mInstances.end();
    InstanceMap::iterator i(begin);
    while (i != end) {
        if ((*i).second == source) {
            ERSoundEvent *event = (*i).first;
            InstanceMap::iterator old(i);
            i++;
            mInstances.erase(old);
            UpdateSndobVolPan(event);
        } else {
            i++;
        }
    }
    GetSoundPlayer()->KillSourceEvent(source);
}

// Wii: Update. Ticks the hit timer, then, in live or travel mode with a lot running, moves the
// ambient score's ear to the camera and sets its hour; last, every sound object's pan.
void cBoxX::Update(u32 time)
{
    if (!g_bBoxXIsInitted)
        return;
    mTimer->UpdateInline();
    g_pHitMan->TimerCallback();
    if ((GetSoundPlayer()->GetGameMode() == 1 || GetSoundPlayer()->GetGameMode() == 4) && mAmbientScore) {
        ELiveMode *live = _gd.mLoadInfo;
        if (live && !live->field_0x20) {
            EVec3 position;
            EVec3 direction;
            int count = 0;
            ESimsCam *camera = _gd.GetPlayerCamera();
            if (camera) {
                GetListenerPosAndDir(camera, position, direction);
                mAmbientScore->UpdateListener(0, position, direction);
                count = 1;
            }
            mAmbientScore->SetListenerCount(count);
            mAmbientScore->SetTime(GetSimulator()->GetGlobal(0) + GetSimulator()->GetGlobal(5) * 0.016667f); // hours and minutes; the game's constant is 0.016667, not 1/60
            mAmbientScore->Update();
        }
    }
    UpdateAllSndobVolPan();
}

// Wii: GetInstanceSurroundVol. The four speaker volumes for a sound at an object. With no
// object (an ID of 0 or less) the first three play at full volume. The near and far distances
// come in quarter tiles; a far that isn't beyond near becomes near plus 2. A Sim with person
// data 0x15 set passes its ID on.
int cBoxX::GetInstanceSurroundVol(int id, u8 near, u8 far, int &a, int &b, int &c, int &d)
{
    a = 0;
    b = 0;
    c = 0;
    d = 0;
    if (id <= 0) {
        a = 0x400;
        b = 0x400;
        c = 0x400;
        return 1;
    }
    cAudioWorldCoord coord;
    if (!cAudioInfo::GetObjectPosition(id, coord))
        return 0;
    EVec3 position(coord.mX, coord.mY, coord.mZ);
    f32 nearDistance = near * 0.25f;
    f32 farDistance = far * 0.25f;
    if (farDistance <= nearDistance)
        farDistance = nearDistance + 2.0f;
    int person = 0;
    cXObject *object = GetObjectModule()->GetObjectFromID(id);
    if (object->IsPerson()) {
        cXPerson *sim = object->GetPerson();
        if (sim && sim->GetPersonData(0x15))
            person = id;
    }
    return GetSurroundVol(position, nearDistance, farDistance, a, b, c, d, person);
}

inline int cBoxX::GetInstanceSurroundVol(int id, cTrack *track, int &a, int &b, int &c, int &d)
{
    return GetInstanceSurroundVol(id, track->GetMinRange(), track->GetMaxRange(), a, b, c, d);
}

// Wii: GetSndobSurroundVols. Sums the speaker volumes of every object playing this event. A
// sound in control group 2 has one volume (at least 1) for the front pair and full volume
// in the third speaker. All four at 0 become 1, 1, 1 and 0.
int cBoxX::GetSndobSurroundVols(ERSoundEvent *event, int &a, int &b, int &c, int &d)
{
    a = 0;
    b = 0;
    c = 0;
    d = 0;
    InstanceMap::iterator first = mInstances.lower_bound(event);
    InstanceMap::iterator last = mInstances.upper_bound(event);
    cTrack *track = g_pHitMan->GetSoundCache()->GetTrackObject(event, false);
    if (!track)
        return 0;
    for (InstanceMap::iterator it(first); it != last; it++) {
        int id = (*it).second;
        int va = 0;
        int vb = 0;
        int vc = 0;
        int vd = 0;
        if (track->GetControlGroup() == 2) {
            GetInstanceVolNoPan(id, track, va);
            if (va < 1)
                va = 1;
            vb = va;
            c = 0x400;
            d = 0;
        } else {
            GetInstanceSurroundVol(id, track, va, vb, vc, vd);
        }
        a += va;
        b += vb;
        c += vc;
        d += vd;
    }
    if (a + b + c + d == 0) {
        c = 1;
        b = 1;
        a = 1;
    }
    return 1;
}

bool BoxxGlobalGetSourceParamValue(int source, int param, int *value)
{
    if (param >= 0x15)
        return false;
    *value = cAudioInfo::GetObjectData(source, param);
    return true;
}
