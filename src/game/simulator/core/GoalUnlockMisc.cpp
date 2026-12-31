#include "common/EGlobal.h"
#include "game/EHouse.h"
#include "game/simulator/core/GoalUnlock.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/Plan.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/core/UIAUDIO.h"

// The unlocks no book asks for. The books open as the player reaches their first lots. Goals 0x3F1 to
// 0x3F6 each bring a motive, and the later ones only plans. A returned number is the tree that tells
// the player, as in TryEvaluateGoals; the first six are not told after lot 8.
s16 GoalUnlock::CheckMiscGoals()
{
    int book = GetUnlockIndex(kBook, 1);
    if (mStatus[book] == 0) {
        if (_globals.mHouse->GetLotNum() >= 2)
            mStatus[book] = 1;
    }
    book++;
    if (mStatus[book] == 0) {
        if (_globals.mHouse->GetLotNum() >= 4)
            mStatus[book] = 1;
    }
    book++;
    if (mStatus[book] == 0) {
        if (_globals.mHouse->GetLotNum() >= 7)
            mStatus[book] = 1;
    }
    book++;
    if (mStatus[book] == 0) {
        if (_globals.mHouse->GetLotNum() >= 11)
            mStatus[book] = 1;
    }
    book++;
    if (mStatus[book] == 0) {
        if (_globals.mHouse->GetLotNum() >= 17)
            mStatus[book] = 1;
    }
    book++;
    if (mStatus[book] == 0) {
        if (_globals.mHouse->GetLotNum() == 18)
            mStatus[book] = 1;
    }

    int index = GetUnlockIndex(kGoal, 0x3f1);
    if (mStatus[index] == 1) {
        if (_globals.mPlayerPerson && _globals.mPlayerPerson->mNeighbor->CountRelationshipsOfType(0, false) > 0)
            mStatus[index] = 2;
    }
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3f1, false);
        mStatus[index] = 3;
        GrantUnlock(kMotive, 0xe);
        if (_globals.mHouse->GetLotNum() <= 8)
            return 0x7e;
    }
    index++;
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3f2, false);
        mStatus[index] = 3;
        GrantUnlock(kMotive, 0x9);
        if (_globals.mHouse->GetLotNum() <= 8)
            return 0x7f;
    }
    index++;
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3f3, false);
        mStatus[index] = 3;
        GrantUnlock(kMotive, 0xc);
        if (_globals.mHouse->GetLotNum() <= 8)
            return 0x80;
    }
    index++;
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3f4, false);
        mStatus[index] = 3;
        GrantUnlock(kMotive, 0xd);
        if (_globals.mHouse->GetLotNum() <= 8)
            return 0x81;
    }
    index++;
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3f5, false);
        mStatus[index] = 3;
        GrantUnlock(kMotive, 0xf);
        if (_globals.mHouse->GetLotNum() <= 8)
            return 0x82;
    }
    index++;
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3f6, false);
        mStatus[index] = 3;
        GrantUnlock(kMotive, 0xb);
        if (_globals.mHouse->GetLotNum() <= 8)
            return 0x83;
    }

    index = GetUnlockIndex(kGoal, 0x3e9);
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3e9, false);
        mStatus[index] = 3;
        return 0x75;
    }
    index++;
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3ea, false);
        mStatus[index] = 3;
        return 0x76;
    }
    index++;
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3eb, false);
        mStatus[index] = 3;
        return 0x77;
    }
    index++;
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3ec, false);
        mStatus[index] = 3;
        return 0x78;
    }
    index++;
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3ed, false);
        mStatus[index] = 3;
        return 0x7a;
    }
    index++;
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3ee, false);
        mStatus[index] = 3;
        return 0x7b;
    }
    index++;
    if (mStatus[index] == 2) {
        UIAUDIO::Instance()->PlaySound(0xB22C2A90);
        PlanManager::GetInstance()->UnlockGroupPlan(0x3ef, true);
        mStatus[index] = 3;
        return 0x7c;
    }
    index++;
    if (mStatus[index] == 2) {
        UIAUDIO::Instance()->PlaySound(0xB22C2A90);
        PlanManager::GetInstance()->UnlockGroupPlan(0x3f0, true);
        mStatus[index] = 3;
        return 0x7d;
    }

    index = GetUnlockIndex(kGoal, 0x3f7);
    if (mStatus[index] == 2) {
        UIAUDIO::Instance()->PlaySound(0xB22C2A90);
        PlanManager::GetInstance()->UnlockGroupPlan(0x3f7, true);
        mStatus[index] = 3;
        return 0x84;
    }

    index = GetUnlockIndex(kGoal, 0x3f8);
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3f8, true);
        mStatus[index] = 3;
        return 0x85;
    }

    index = GetUnlockIndex(kGoal, 0x3f9);
    if (mStatus[index] == 2) {
        PlanManager::GetInstance()->UnlockGroupPlan(0x3f9, true);
        mStatus[index] = 3;
        return 0x86;
    }
    return 0;
}
