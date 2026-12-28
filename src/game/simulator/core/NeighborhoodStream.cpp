#include "game/simulator/core/Neighborhood.h"
#include "common/EGlobal.h"
#include "common/ReconBuffer.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Plan.h"
#include "weather/WeatherManager.h"

// GoalUnlock::DoStream's body, which PS2 also inlines here.
static inline void StreamGoals(GoalUnlock *goals, ReconBuffer *buffer, int version)
{
    if (version <= 0x10) {
        buffer->Recon8(goals->mStatus, 0x4E);
        goals->ClearGoalsAndUnlocks();
    } else if (version <= 0x7A) {
        buffer->Recon8(goals->mStatus, 0x80);
        goals->ClearGoalsAndUnlocks();
    } else {
        if (buffer->IsWriting())
            goals->mStatus[0x7F] = 1;
        buffer->Recon8(goals->mStatus, 0x80);
        if (buffer->IsReading() && goals->mStatus[0x7F] != 1)
            goals->ClearGoalsAndUnlocks();
    }
}

inline void LotManager::DoStream(ReconBuffer *buffer, int)
{
    s16 count;
    if (buffer->IsReading()) {
        buffer->Recon16(&count, 1);
    } else {
        count = 0x1b;
        buffer->Recon16(&count, 1);
    }
    for (int i = 0; i < count; i++) {
        buffer->Recon16((s16 *)&mLots[i].mFlags, 1);
        buffer->Recon32(&mLots[i].mExitTime, 1);
    }
    buffer->Recon16(&mHomeTiki, 1);
    if (buffer->IsReading()) {
        buffer->Recon16(&count, 1);
    } else {
        count = 0x48;
        buffer->Recon16(&count, 1);
    }
    buffer->Recon8((s8 *)mTransitions, count);
}

inline void LotHelper::ResetResFiles()
{
    mCount = 0;
    mQueuedCount = 0;
    for (int i = 0; i < 1024; i++) {
        mGuids[i] = 0;
        mLots[i] = 0;
    }
}

inline void LotHelper::DoStream(ReconBuffer *buffer, int)
{
    if (buffer->IsReading())
        ResetResFiles();
    else
        FinalizeQueuedResFileAdds();
    buffer->Recon16(&mCount, 1);
    for (int i = 0; i < mCount; i++) {
        buffer->Recon32((int *)&mGuids[i], 1);
        buffer->Recon32((int *)&mLots[i], 1);
    }
}

// Reading keeps variable 1 as it was, unless it is over 1. The two override_ngh_tutorial
// settings replace variables 1 and 2.
void Neighborhood::DoStream(ReconBuffer *buffer, int version)
{
    s16 saved = mVars[1];
    buffer->Recon16(mVars, 0x24);
    if (buffer->IsReading()) {
        mVars[1] = saved;
        EGlobal *globals = Globs::pEORGlobals;
        if ((u16)mVars[1] > 1)
            SetNeighborhoodVar(1, 0);
        if (globals->mOverrideNghTutorialStage != 0xff)
            SetNeighborhoodVar(1, globals->mOverrideNghTutorialStage);
        if (globals->mOverrideNghTutorialHouse != 0xff)
            SetNeighborhoodVar(2, globals->mOverrideNghTutorialHouse);
    }
    buffer->ReconString(mName);
    if (version >= 0x7b) {
        buffer->Recon32((int *)&mEventFlags, 1);
        buffer->Recon32((int *)&mMoreEventFlags, 1);
    }
    if (version >= 0x6e)
        StreamGoals(&mGoals, buffer, version);
    if (version >= 0x77)
        PlanManager::GetInstance()->DoStream(buffer, version);
    if (version >= 0x78)
        LotManager::Instance()->DoStream(buffer, version);
    if (version >= 0x7e) {
        WeatherManager *weather = Globs::pWeatherManager;
        if (weather)
            weather->DoStream(buffer, version);
    }
    if (version >= 0x7f)
        mLotHelper.DoStream(buffer, version);
}
