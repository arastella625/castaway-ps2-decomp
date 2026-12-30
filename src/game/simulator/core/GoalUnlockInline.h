#ifndef GAME_SIMULATOR_CORE_GOALUNLOCKINLINE_H
#define GAME_SIMULATOR_CORE_GOALUNLOCKINLINE_H

#include "game/simulator/core/GoalUnlock.h"
#include "game/simulator/core/Plan.h"
#include "game/ui/core/UIAUDIO.h"

// The six CheckBook functions have this inline. It opens the plans of a goal, page or book. When
// there are none to open, the sound for one that is completed plays here. The name is ours.
static inline void CompleteGoal(s16 group)
{
    if (!PlanManager::GetInstance()->UnlockGroupPlan(group, false))
        UIAUDIO::Instance()->PlaySound(0xF72F0A3C);
}

#endif
