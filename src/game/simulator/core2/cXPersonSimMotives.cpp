#include "game/simulator/core/GoalUnlock.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

// Wii: SetMotive, inlined here on PS2.
static inline void SetMotiveInline(cXPerson *person, int index, f32 value)
{
    person->mMotives.mMotives[index] = value;
}

// One tick of the Sim's motives, unless the object is held still (variable 0x22) or out of the
// world. While person data 0xA is set they only get tidied. A motive the game has not unlocked yet
// stays at 0, except on a chimp or a boar.
void cXPerson::SimMotives()
{
    if (mVars[0x22] == 0 && IsInWorldOutOfLine()) {
        if (GetPersonData(0xa))
            GetMotives()->Cleanup();
        else
            GetMotives()->Sim();
        IGoalUnlock *goals = GetNeighborhood()->GetGoalAndUnlockData();
        if (!IsChimp() && !IsBoar() && goals->AreAnyMotivesLocked()) {
            if (goals->IsLocked(IGoalUnlock::kMotive, 8))
                SetMotiveInline(this, 5, 0.0f);
            if (goals->IsLocked(IGoalUnlock::kMotive, 9))
                SetMotiveInline(this, 6, 0.0f);
            if (goals->IsLocked(IGoalUnlock::kMotive, 10))
                SetMotiveInline(this, 7, 0.0f);
            if (goals->IsLocked(IGoalUnlock::kMotive, 11))
                SetMotiveInline(this, 9, 0.0f);
            if (goals->IsLocked(IGoalUnlock::kMotive, 12))
                SetMotiveInline(this, 8, 0.0f);
            if (goals->IsLocked(IGoalUnlock::kMotive, 13))
                SetMotiveInline(this, 15, 0.0f);
            if (goals->IsLocked(IGoalUnlock::kMotive, 14))
                SetMotiveInline(this, 14, 0.0f);
            if (goals->IsLocked(IGoalUnlock::kMotive, 15))
                SetMotiveInline(this, 13, 0.0f);
        }
        CalcHappy();
    }
}
