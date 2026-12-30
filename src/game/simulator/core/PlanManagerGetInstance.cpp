#include "game/simulator/core/Plan.h"

PlanManager *PlanManager::GetInstance()
{
    return GetInstanceInline();
}
