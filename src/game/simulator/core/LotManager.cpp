// LotManager: which lots and which ways between them are open, and when the tribe last left
// each lot. docs/formats/plans.md says which notifications reach it.
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/EHouse.h"
#include "common/EGlobal.h"

// Opens or closes the ways between lots. Every event comes from a tree, through primitive 0x2F.
void LotManager::EventHappened(s16 event)
{
    switch (event) {
    case 1:
    case 2:
        break;
    case 15: {
        u16 lot = _globals.mHouse->GetLotNum();
        mLots[lot - 1].mFlags |= 2;
        break;
    }
    case 3: {
        u16 lot = _globals.mHouse->GetLotNum();
        if (!(mLots[lot - 1].mFlags & 2))
            mLots[lot - 1].mFlags |= 2;
        mHomeTiki = GetNeighborhood()->GetHouseNumber();
        break;
    }
    case 4:
        mTransitions[0] = ClearFlag(mTransitions[0], 1);
        mTransitions[1] = ClearFlag(mTransitions[1], 1);
        mTransitions[2] |= 1;
        mTransitions[3] |= 1;
        break;
    case 5:
        mTransitions[14] |= 1;
        mTransitions[15] |= 1;
        break;
    case 6:
        mTransitions[32] |= 1;
        mTransitions[33] |= 1;
        break;
    case 7:
        mTransitions[42] |= 1;
        mTransitions[43] |= 1;
        break;
    case 8:
        mTransitions[66] |= 1;
        mTransitions[67] |= 1;
        mTransitions[68] |= 1;
        mTransitions[69] |= 1;
        break;
    case 9: {
        mTransitions[10] |= 1;
        mTransitions[13] |= 1;
        mTransitions[11] |= 1;
        mTransitions[12] |= 1;
        mTransitions[52] |= 1;
        mTransitions[53] |= 1;
        IGoalUnlock *goals = GetNeighborhood()->GetGoalAndUnlockData();
        if (goals) {
            goals->GrantUnlock(IGoalUnlock::kMotive, 0x11);
            goals->GrantUnlock(IGoalUnlock::kGoal, 0x20A);
        }
        break;
    }
    case 10:
        mTransitions[48] |= 3;
        mTransitions[49] |= 3;
        break;
    case 11:
        mTransitions[30] |= 2;
        mTransitions[31] |= 2;
        break;
    case 16:
        mTransitions[20] |= 3;
        mTransitions[21] |= 3;
        break;
    case 17:
        mTransitions[24] |= 3;
        mTransitions[25] |= 3;
        break;
    case 13:
        mTransitions[70] |= 1;
        mTransitions[71] |= 1;
        break;
    case 12:
        mTransitions[28] |= 1;
        mTransitions[29] |= 1;
        break;
    case 14: {
        IGoalUnlock *goals = GetNeighborhood()->GetGoalAndUnlockData();
        if (goals)
            goals->GrantUnlock(IGoalUnlock::kMotive, 0x12);
        break;
    }
    }
}

void LotManager::LotEntered(s16 lot)
{
    if (lot <= 0 || lot > 0x1b)
        return;
    if (mLots[lot - 1].mFlags & 1)
        return;
    mLots[lot - 1].mFlags |= 1;
    GameTime now;
    now.SetToCurrentTime();
    mLots[lot - 1].mExitTime = now.GetSecondsSinceEpoch();
    if (lot > 1) {
        IGoalUnlock *goals = GetNeighborhood()->GetGoalAndUnlockData();
        goals->GrantUnlock(IGoalUnlock::kMotive, 8);
        goals->GrantUnlock(IGoalUnlock::kMotive, 10);
    }
    if (lot > 7) {
        IGoalUnlock *goals = GetNeighborhood()->GetGoalAndUnlockData();
        goals->GrantUnlock(IGoalUnlock::kGoal, 0x3F1);
        goals->GrantUnlock(IGoalUnlock::kGoal, 0x3F2);
        goals->GrantUnlock(IGoalUnlock::kGoal, 0x3F3);
        goals->GrantUnlock(IGoalUnlock::kGoal, 0x3F4);
        goals->GrantUnlock(IGoalUnlock::kGoal, 0x3F5);
        goals->GrantUnlock(IGoalUnlock::kGoal, 0x3F6);
    }
}

static inline int GetCurrentSeconds()
{
    GameTime now;
    now.SetToCurrentTime();
    return now.GetSecondsSinceEpoch();
}

// Globals 0x25 and 0x26 become the minutes and hours since the tribe left this lot, for its
// trees; -1 for either over 0x7FFF. It is game time: GameTime reads the simulator's clock.
void LotManager::SetTimeSinceLastLotExit()
{
    int lot = _globals.mHouse->GetLotNum() - 1;
    if (lot < 0 || lot >= 0x1b)
        return;
    if ((mLots[lot].mFlags & 1) == 0) {
        mLots[lot].mExitTime = GetCurrentSeconds();
    }
    int minutes = (GetCurrentSeconds() - mLots[lot].mExitTime) / 60;
    int hours = minutes / 60;
    if (minutes > 0x7FFF)
        minutes = -1;
    if (hours > 0x7FFF)
        hours = -1;
    gSimulator->SetTimeLotLastLoaded(minutes, hours);
}

LotManager *LotManager::InstanceOutOfLine()
{
    return Instance();
}

LotManager::LotManager()
{
    mHomeTiki = -1;
    mTransition = new LotToLotTransition;
    LotToLotTransition::Initialize();
}

bool LotManager::HasLotBeenVisitedOutOfLine(s16 lot) const
{
    if (lot <= 0 || lot > 0x1b)
        return 0;
    return TestFlag(mLots[lot - 1].mFlags, 1);
}

int LotManager::DoesLotHaveTiki(s16 lot) const
{
    if (lot <= 0 || lot > 0x1b)
        return 0;
    return TestFlag(mLots[lot - 1].mFlags, 2);
}

s16 LotManager::WhereIsHomeTikiOutOfLine() const
{
    return WhereIsHomeTiki();
}

void LotManager::TransitionUsed(s16 id)
{
    if (id <= 0 || id >= 0x48)
        return;
    mTransitions[id - 1] |= 4;
}

void LotManager::SetLotExitTimeNow()
{
    int lot = _globals.mHouse->GetLotNum() - 1;
    GameTime now;
    now.SetToCurrentTime();
    mLots[lot].mExitTime = now.GetSecondsSinceEpoch();
}

void LotManager::UnlockEverythingOutOfLine()
{
    UnlockEverything();
}

bool LotManager::CanSimGetToLotOutOfLine(s16 id, s8 from, s8 to, s16 &steps, float &distance, u8 *path)
{
    return CanSimGetToLot(id, from, to, steps, distance, path);
}

// A new game: only the first lot has been seen. The ways the portals' table 0x200B has a 0 for
// are open, and all but a few can be taken from both ends.
void LotManager::Reset()
{
    memset(mTransitions, 0, sizeof(mTransitions));
    memset(this, 0, 0xd8);
    ObjectFolder *folder = GetObjectFolder();
    ConsoleAutoRefCount<ObjectDataBehaviorConstants> constants(
        folder->GetNamespaceSelector(folder->GetSelectorByGUID(0xf85f)->GetSemiNamespaceID())
            ->GetBehaviorConstants(0x200b));
    if (constants)
        constants->AddRef();
    LotEntered(1);
    for (u8 i = 1; i < constants->CountValues(); i++) {
        if (!constants->GetValue(i))
            mTransitions[i - 1] |= 1;
        if (i != 0xf && i != 0x15 && i != 0x16 && i != 0x19 && i != 0x1a && i != 0x1f && i != 0x20 &&
            i != 0x23 && i != 0x24 && i != 0x31 && i != 0x32 && i != 0x39 && i != 0x3a && i != 0x47 &&
            i != 0x48)
            mTransitions[i - 1] |= 2;
    }
}
