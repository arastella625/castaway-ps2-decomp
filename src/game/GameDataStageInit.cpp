#include "game/GameData.h"
#include "engine/core/EClockMan.h"
#include "game/animation/QTimer.h"

// Wii's names, statics of GameData; GameDataStage.cpp has the rest of the stages' functions.
extern QTimer s_stageTimer;             // 0x514CA0
extern f32 s_fStageTotal;               // 0x50A70C
extern int s_iStage;                    // 0x50A710
extern int s_iStageCntMax;              // 0x50A714
extern const f32 *s_pStageDelta;        // 0x50A718
extern f32 s_fWorstIterationTime;       // 0x50A71C
extern int s_iWorstIterationStageStart; // 0x50A720
extern int s_iWorstIterationStageEnd;   // 0x50A724
extern f32 s_fScaleFactor;              // 0x50A728
extern f32 s_fStageDelta[0x40];         // 0x5B8CD0  each stage's share of the whole
extern f32 s_fStageDeltaRecip[0x40];    // 0x5B8DD0
extern f32 s_fStageDeltaActual[0x40];   // 0x5B8ED0

static inline void SetLastTime(QTimer &timer)
{
    timer.mLast = _sysclock.GetSec();
}

// How long each stage of the load screen should take; from the times given, or all the same.
void GameData::StageInitTiming(const float *timing, int count) const
{
    if (count > 0x40)
        count = 0x40;
    s_iStage = 0;
    s_iStageCntMax = count;
    s_pStageDelta = timing;
    s_fWorstIterationTime = 0.0f;
    s_iWorstIterationStageStart = -1;
    s_iWorstIterationStageEnd = -1;
    s_fStageTotal = 0.0f;
    f32 factor = 1.0f;
    s_fScaleFactor = factor;
    int i;
    if (timing) {
        for (int i = 0; i < count; i++)
            s_fStageTotal += timing[i] * factor;
    }
    f32 scale;
    if (s_fStageTotal != 0.0f)
        scale = 1.0f / s_fStageTotal;
    else
        scale = 1.0f;
    for (i = 0; i < count; i++) {
        f32 time = 0.0f;
        if (timing)
            time = timing[i] * factor;
        s_fStageDelta[i] = time * scale;
        f32 recip = 1.0f;
        if (time != 0.0f)
            recip = 1.0f / time;
        s_fStageDeltaRecip[i] = recip;
        s_fStageDeltaActual[i] = 0.0f;
    }
    for (; i < 0x40; i++) {
        s_fStageDelta[i] = 0.0f;
        s_fStageDeltaRecip[i] = 1.0f;
        s_fStageDeltaActual[i] = 0.0f;
    }
    SetLastTime(s_stageTimer);
}
