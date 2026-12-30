#include "game/simulator/core/GoalUnlock.h"
#include "common/ReconBuffer.h"
#include "game/simulator/core/Plan.h"
#include "game/cas/CasUtils.h"
#include "game/simulator/core/ClothingItem.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/objectdata/XObjLang.h"

// The status table's accessors. The bodies follow the Wii build, where GetUnlockIndex(int,
// int, int) is a function; PS2 inlines it.

GoalUnlock::~GoalUnlock()
{
}

// Saves up to version 0x10 held 0x4E bytes, up to 0x7A the full table; both are read and then
// cleared. Later saves keep the table unless the last byte, set when writing, is missing.
void GoalUnlock::DoStream(ReconBuffer *buffer, int version)
{
    if (version <= 0x10) {
        buffer->Recon8(mStatus, 0x4E);
        ClearGoalsAndUnlocks();
    } else if (version <= 0x7A) {
        buffer->Recon8(mStatus, 0x80);
        ClearGoalsAndUnlocks();
    } else {
        if (buffer->IsWriting())
            mStatus[0x7F] = 1;
        buffer->Recon8(mStatus, 0x80);
        if (buffer->IsReading() && mStatus[0x7F] != 1)
            ClearGoalsAndUnlocks();
    }
}

int GoalUnlock::GetUnlockCount(UnlockType type)
{
    switch (type) {
    case kBook:
        return 6;
    case kPage:
        return 0x12;
    case kGoal:
        return 0x48;
    }
    return 0;
}

bool GoalUnlock::IsUsed(UnlockType type, s16 id)
{
    int index = GetUnlockIndex(type, id);
    if (index == -1)
        return false;
    if (type == kMotive)
        return true;
    return mStatus[index] != -1;
}

bool GoalUnlock::IsUsed(int book, int page, int goal)
{
    int index = GetUnlockIndex(book, page, goal);
    if (index == -1)
        return false;
    return mStatus[index] != -1;
}

bool GoalUnlock::IsLocked(UnlockType type, s16 id)
{
    int index = GetUnlockIndex(type, id);
    if (index == -1)
        return false;
    if (type == kMotive) {
        s16 bit = id % 8;
        return (mStatus[index] & (u8)(1 << bit)) == 0;
    }
    return mStatus[index] == 0;
}

bool GoalUnlock::IsUnlocked(UnlockType type, s16 id)
{
    int index = GetUnlockIndex(type, id);
    if (index == -1)
        return false;
    if (type == kMotive) {
        s16 bit = id % 8;
        return (mStatus[index] & (u8)(1 << bit)) != 0;
    }
    return mStatus[index] > 0;
}

bool GoalUnlock::IsUnlocked(int book, int page, int goal)
{
    int index = GetUnlockIndex(book, page, goal);
    if (index == -1)
        return false;
    return mStatus[index] > 0;
}

bool GoalUnlock::IsCompleted(UnlockType type, s16 id)
{
    int index = GetUnlockIndex(type, id);
    if (index == -1)
        return false;
    if (type == kMotive) {
        s16 bit = id % 8;
        u8 mask = 1 << bit;
        u8 bits = mStatus[index];
        return (bits & mask) != 0;
    }
    // The game compares the type with kGoal here and does the same on both sides; only a
    // dead load of 2 in a branch-likely delay slot is left of the test.
    if (type == kGoal)
        return mStatus[index] == 3;
    return mStatus[index] == 3;
}

// The game tests the goal's sign and does the same on both sides.
bool GoalUnlock::IsCompleted(int book, int page, int goal)
{
    int index = GetUnlockIndex(book, page, goal);
    if (index == -1)
        return false;
    if (goal >= 0)
        return mStatus[index] == 3;
    return mStatus[index] == 3;
}

s16 GoalUnlock::GetStatus(UnlockType type, s16 id)
{
    if (type == kMotive)
        return IsCompleted(type, id) != 0;
    int index = GetUnlockIndex(type, id);
    if (index == -1)
        return -1;
    return mStatus[index];
}

void GoalUnlock::SetStatus(UnlockType type, s16 id, s16 status)
{
    if (type == kMotive) {
        if (status == 1)
            GrantUnlock(type, id);
        return;
    }
    int index = GetUnlockIndex(type, id);
    if (index != -1)
        mStatus[index] = status;
}

// A motive gets its bit; a goal goes from unlocked to 2; anything else from locked to unlocked.
void GoalUnlock::GrantUnlock(UnlockType type, s16 id)
{
    int index = GetUnlockIndex(type, id);
    if (index == -1)
        return;
    if (type == kMotive) {
        s16 mask = 1 << id % 8;
        mStatus[index] |= mask;
    } else if (type == kGoal) {
        if (mStatus[index] == 1)
            mStatus[index] = 2;
    } else {
        if (mStatus[index] == 0)
            mStatus[index] = 1;
    }
}

bool GoalUnlock::IsRecentlyUnlocked(UnlockType type, s16 id)
{
    return false;
}

void GoalUnlock::SetRecentlyUnlocked(UnlockType type, s16 id, bool recent)
{
}

// Motive bits 8 to 15 are all set when nothing is locked.
bool GoalUnlock::AreAnyMotivesLocked()
{
    return (u8)~mStatus[GetUnlockIndex(kMotive, 8)] != 0;
}

// The motive's bit number, -1 for a motive with no unlock.
bool GoalUnlock::IsMotiveUnlocked(int motive)
{
    s16 bits[16] = { -1, -1, -1, -1, -1, 8, 9, 10, 12, 11, -1, -1, -1, 15, 14, 13 };
    if (motive < 0 || motive >= 16)
        return false;
    if (bits[motive] == -1)
        return false;
    return IsUnlocked(kMotive, bits[motive]);
}

// Book 0 is the miscellaneous goals. A book that is locked or already completed is skipped.
s16 GoalUnlock::TryEvaluateGoals(s16 book)
{
    if (!PlanManager::GetInstance())
        return 0;
    if (book == 0)
        return CheckMiscGoals();
    int index = GetUnlockIndex(kBook, book);
    if (index == -1)
        return 0;
    s8 status = mStatus[index];
    if (status == 0)
        return 0;
    if (status == 3)
        return 0;
    switch (book) {
    case 1:
        return CheckBook1();
    case 2:
        return CheckBook2();
    case 3:
        return CheckBook3();
    case 4:
        return CheckBook4();
    case 5:
        return CheckBook5();
    case 6:
        return CheckBook6();
    }
    return 0;
}

// Harvesting some resources for the first time grants a goal; four resources share 0x143.
void GoalUnlock::ResourceHarvested(s16 resource)
{
    if (resource == 0x7b)
        GrantUnlock(kGoal, 0x3e9);
    if (resource == 0x6f)
        GrantUnlock(kGoal, 0x3ec);
    if (resource == 0x9a)
        GrantUnlock(kGoal, 0x3ea);
    if (resource == 0x8f)
        GrantUnlock(kGoal, 0x3eb);
    if (resource == 0x99)
        GrantUnlock(kGoal, 0x3ed);
    if (resource == 0x12e)
        GrantUnlock(kGoal, 0x19d);
    if (resource == 0x12c)
        GrantUnlock(kGoal, 0x141);
    if (resource == 0xd9 || resource == 0x102 || resource == 0x10a || resource == 0x10e)
        GrantUnlock(kGoal, 0x143);
}
// Wii body. The ids are 1-based decimal: a book 1-6, a page 11-63 (book, page), a goal
// 111-634 (book, page, goal); goals from 1000 up are the misc goals after the books'.
// Building a plan completes goals: a range or a single plan per goal. Plans 0x38, 0x3C, 0x40
// and 0x44 first unlock motive 0x1B, and a second one grants goal 0x264. A plan from 300 to
// 461 whose token is clothing for body part 0x1E grants goal 0xE0.
void GoalUnlock::PlanMade(s16 plan)
{
    if (plan >= 0xd6 && plan <= 0xe6) {
        GrantUnlock(kGoal, 0x72);
        GrantUnlock(kGoal, 0x3f2);
    } else if (plan == 0x6c) {
        GrantUnlock(kGoal, 0xe7);
    } else if (plan >= 0xc && plan <= 0x13) {
        GrantUnlock(kGoal, 0xde);
    } else if (plan >= 0x49 && plan <= 0x55) {
        GrantUnlock(kGoal, 0xdf);
    } else if (plan >= 0x185 && plan <= 0x188) {
        GrantUnlock(kGoal, 0x26f);
    } else if (plan == 0x15) {
        GrantUnlock(kGoal, 0x6f);
    } else if (plan == 0x16) {
        GrantUnlock(kGoal, 0x6f);
        GrantUnlock(kGoal, 0x3ee);
    } else if (plan == 0x32) {
        GrantUnlock(kGoal, 0x26e);
    } else {
        if (plan == 0x38 || plan == 0x3c || plan == 0x40 || plan == 0x44) {
            if (!IsCompleted(kGoal, 0x264)) {
                if (IsCompleted(kMotive, 0x1b))
                    GrantUnlock(kGoal, 0x264);
                else
                    GrantUnlock(kMotive, 0x1b);
            }
        }
        if (plan >= 300 && plan <= 461) {
            const Plan *made = PlanManager::GetInstance()->GetPlanByID(plan);
            if (made) {
                const ClothingItemsRow *row = InventoryItems::GetClothingItemsRowOutOfLine(made->mTokenID);
                if (row && CasUtils::GetBodyPartByName(row->mBodyPartName) == 0x1e)
                    GrantUnlock(kGoal, 0xe0);
            }
        }
    }
}

// Opens books 1 to 6 and the listed pages of books 2 to 6 (page id = book * 10 + page),
// through the virtual GrantUnlock.
void GoalUnlock::OpenAllBooksAndPages()
{
    GrantUnlock(kBook, 1);
    GrantUnlock(kBook, 2);
    GrantUnlock(kPage, 0x15);
    GrantUnlock(kPage, 0x16);
    GrantUnlock(kPage, 0x17);
    GrantUnlock(kBook, 3);
    GrantUnlock(kPage, 0x1f);
    GrantUnlock(kPage, 0x20);
    GrantUnlock(kBook, 4);
    GrantUnlock(kPage, 0x29);
    GrantUnlock(kPage, 0x2a);
    GrantUnlock(kBook, 5);
    GrantUnlock(kPage, 0x33);
    GrantUnlock(kPage, 0x34);
    GrantUnlock(kPage, 0x35);
    GrantUnlock(kBook, 6);
    GrantUnlock(kPage, 0x3d);
    GrantUnlock(kPage, 0x3e);
    GrantUnlock(kPage, 0x3f);
}

// NON_MATCHING: 55 of 80 words align (dr.ps1). The book and page cases match; the rest is
// `id` in a3 where the game has a2, which follows from the goal case: the game divides by
// 100 first with both constants in v0/v1, keeps the goal raw until its check and reuses
// the dead id register for it. Tried: raw 1-based checks (andi 0xffff on the short),
// zero-based locals (this one), positive tests for the book, a raw goal (81 words), the
// remainder in its own local, one combined test (82 words).
#ifdef NON_MATCHING
int GoalUnlock::GetUnlockIndex(UnlockType type, s16 id)
{
    switch (type) {
    case kBook: {
        int book = id - 1;
        if (book >= 0 && book < 6)
            return book;
        return -1;
    }
    case kPage: {
        int book = id / 10 - 1;
        int page = id % 10;
        if (book < 0 || book >= 6)
            return -1;
        if (page < 1 || page > 3)
            return -1;
        return 6 + book * 3 + (page - 1);
    }
    case kGoal: {
        if (id >= 1000)
            return id - 896;
        int book = id / 100 - 1;
        int page = id % 100 / 10 - 1;
        int goal = id % 10 - 1;
        if (book < 0 || book >= 6)
            return -1;
        if (page < 0 || page >= 3)
            return -1;
        if (goal < 0 || goal >= 4)
            return -1;
        return 0x18 + book * 12 + page * 4 + goal;
    }
    case kMotive:
        return id / 8 + 0x60;
    }
    return -1;
}
#endif

#ifdef NON_MATCHING
// 0x1EF7A8, 3 of 230 words differ: the first loop adds to a second copy of mStatus's address (a1),
// ours to s0 in both loops, so the second loop also sets its 1 again where the game has a nop.
// Tried: one counter and two, while and do loops, u32 and s16 counters, a pointer to either
// loop's bytes, <= limits, do { } while (0) round either loop.
// A new game: all but the first pages and goals locked, and the goals the game has no use for marked.
void GoalUnlock::ClearGoalsAndUnlocks()
{
    memset(mStatus, 0, sizeof(mStatus));
    for (int i = 0x18; i < 0x60; i++)
        mStatus[i] = 1;
    for (int i = 0x68; i < 0x7f; i++)
        mStatus[i] = 1;
    SetStatus(kPage, 0xc, -1);
    SetStatus(kGoal, 0x86, -1);
    SetStatus(kGoal, 0xd5, -1);
    SetStatus(kGoal, 0xd6, -1);
    SetStatus(kGoal, 0xe9, -1);
    SetStatus(kGoal, 0xea, -1);
    SetStatus(kGoal, 0x144, -1);
    SetStatus(kPage, 0x21, -1);
    SetStatus(kGoal, 0x19e, -1);
    SetStatus(kGoal, 0x1a7, -1);
    SetStatus(kGoal, 0x1a8, -1);
    SetStatus(kPage, 0x2b, -1);
    SetStatus(kGoal, 0x214, -1);
    SetStatus(kGoal, 0x215, -1);
    SetStatus(kGoal, 0x216, -1);
    SetStatus(kGoal, 0x265, -1);
    SetStatus(kGoal, 0x266, -1);
    SetStatus(kGoal, 0x278, -1);
    SetStatus(kGoal, 0x279, -1);
    SetStatus(kGoal, 0x27a, -1);
    NamespaceSelector *names = GetObjectFolder()->GetNamespaceSelector(sGlobNamespaceID);
    if (names) {
        ObjectDataBehaviorConstants *table = names->GetBehaviorConstants(0x13c);
        ConsoleAutoRefCount<ObjectDataBehaviorConstants> constants(table);
        if (table)
            table->AddRef();
        if (constants)
            field_0x84 = constants->GetValue(2);
        else
            field_0x84 = 30;
    }
}
#endif
