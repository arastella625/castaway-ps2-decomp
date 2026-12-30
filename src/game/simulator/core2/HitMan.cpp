#include "game/simulator/core2/HitMan.h"

#include "common/EASTLTreeTypes.h"

typedef eastl::list<cTrack *, eastl::allocator> TrackList;

// Defined in EASTLTree.cpp.
template <> void cHitMan::ControlGroupMap::base_type::DoNukeSubtree(cHitMan::ControlGroupMap::node_type *node);
template <> void cHitMan::DuckMap::base_type::DoNukeSubtree(cHitMan::DuckMap::node_type *node);

cHitMan::cHitMan()
    : mActiveTracks(eastl::allocator()), mReady(0), mControlGroups(eastl::allocator()),
      mDataHandler(0), mDuckMap(eastl::allocator())
{
    mSoundCache = new cSoundCache;
}

cHitMan::~cHitMan()
{
    delete mSoundCache;
    mSoundCache = 0;
}

int cHitMan::Init()
{
    for (int i = -10; i <= 0x400; i++)
        SetSequenceGroupTrackId(i, 0);
    g_pHitMan = this;
    cHitTimer &timer = mTimer;
    timer.mCount = 0;
    timer.mRunning = 1;
    timer.Start();
    mReady = 1;
    return 1;
}

// Every track of this group that is still in the cache takes the new volume.
int cHitControlGroup::SetVolume(int volume)
{
    mVolume = volume;
    TrackList *tracks = g_pHitMan->ActiveTrackList();
    TrackList::iterator i;
    TrackList::iterator end = tracks->end();
    for (i = tracks->begin(); i != end; i++) {
        cTrack *track = *i;
        if (g_pHitMan->GetSoundCache()->IsInMemory(track) && track->GetControlGroup() == mID)
            track->UpdateVolPan();
    }
    return 1;
}

// At most 64 tracks. They are collected first because an update can change the list.
void cHitMan::UpdateActiveTrackVolumes()
{
    cTrack *tracks[64];
    int count = 0;
    TrackList::iterator i = mActiveTracks.begin();
    int index;
    for (index = 0; index < 64 && i != mActiveTracks.end(); index++, i++) {
        tracks[index] = *i;
        count++;
    }
    for (index = 0; index < count; index++) {
        if (tracks[index])
            tracks[index]->UpdateVolPan();
    }
}

void cHitMan::TimerCallback()
{
    if (mReady) {
        mTimer.UpdateInline();
        for (mUpdatePos = mActiveTracks.begin(); mUpdatePos != mActiveTracks.end();) {
            TrackList::iterator current = mUpdatePos;
            cTrack *track = *current;
            if (track && g_pHitMan->GetSoundCache()->IsInMemory(track))
                track->HandleTimerCallback();
            if (mUpdatePos == current)
                mUpdatePos++;
        }
    }
}

int cHitMan::RemoveFromUpdateList(const cTrack *track)
{
    TrackList::iterator i;
    for (i = mActiveTracks.begin(); i != mActiveTracks.end(); i++) {
        if (*i == track)
            break;
    }
    if (i == mActiveTracks.end())
        return 0;
    if (i == mUpdatePos)
        mUpdatePos++;
    mActiveTracks.erase(i);
    return 1;
}

int cHitMan::RegisterSourceDataRequestHandler(bool (*handler)(int, int, int *))
{
    mDataHandler = handler;
    return 1;
}
