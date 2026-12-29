#include "game/GameData.h"
#include "engine/core/EClockMan.h"
#include "game/animation/QTimer.h"

// Wii's names, statics of GameData: how long each stage of a load screen takes.
extern QTimer s_stageTimer;             // 0x514CA0
extern QTimer s_frameTimer;             // 0x514CA8
extern int s_iStage;                    // 0x50A710
extern int s_iStageCntMax;              // 0x50A714
extern f32 s_fWorstIterationTime;       // 0x50A71C
extern int s_iWorstIterationStageStart; // 0x50A720
extern int s_iWorstIterationStageEnd;   // 0x50A724
extern f32 s_fStageDeltaActual[0x40];   // 0x5B8ED0

// Wii: QTimer's functions of these names, inlined on PS2.
static inline f32 RealTime()
{
    return _pClockMan->GetSec(&_sysclock);
}

static inline f32 Time(QTimer &timer)
{
    return RealTime() - timer.field_0x0;
}

static inline f32 LastTime(QTimer &timer)
{
    return RealTime() - timer.field_0x4;
}

static inline void SetLastTime(QTimer &timer)
{
    timer.field_0x4 = RealTime();
}

void GameData::StageStartFrame() const
{
    SetLastTime(s_frameTimer);
}

void GameData::StageEndFrame(const char *name, int from, int to) const
{
    if (from > s_iStageCntMax || to > s_iStageCntMax)
        return;
    Time(s_frameTimer);
    f32 time = LastTime(s_frameTimer);
    if (time > 1.0f / 30.0f && time > s_fWorstIterationTime) {
        s_fWorstIterationTime = time;
        s_iWorstIterationStageStart = from;
        s_iWorstIterationStageEnd = to;
    }
    if (from != to) {
        Time(s_stageTimer);
        time = LastTime(s_stageTimer);
        s_fStageDeltaActual[from] = time;
        SetLastTime(s_stageTimer);
        s_iStage = to;
    }
}

// It printed each stage's time once; only the loop is left.
void GameData::StageOutputActualTimes(const char *name) const
{
    for (int i = 0; i < s_iStage; i++)
        ;
}
