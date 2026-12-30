#ifndef GAME_SIMULATOR_CORE_GOALUNLOCK_H
#define GAME_SIMULATOR_CORE_GOALUNLOCK_H

#include "common/types.h"

class ReconBuffer;

// Wii: IGoalUnlock, the interface GoalUnlock implements. The slot order is GoalUnlock's vtable
// at 0x4BC0B0; the Wii mangled names give the parameter types. Neighborhood::GetGoalAndUnlockData
// returns the GoalUnlock at Neighborhood +0xC4 as one. Return types of slots with no decompiled
// body are guesses.
class IGoalUnlock {
public:
    // The enumerator names are ours, from GetUnlockCount and GetUnlockIndex: 6 books, each
    // with 3 pages, each with 4 goals; 3 finds nothing; 4 is a bit per motive from byte 0x60.
    enum UnlockType {
        kBook = 0,
        kPage = 1,
        kGoal = 2,
        kMotive = 4
    };

    virtual void ClearGoalsAndUnlocks() = 0;                        // slot 0
    virtual int GetUnlockCount(UnlockType type) = 0;                // slot 1
    virtual bool IsUsed(UnlockType type, s16 id) = 0;               // slot 2
    virtual bool IsLocked(UnlockType type, s16 id) = 0;             // slot 3
    virtual bool IsUnlocked(UnlockType type, s16 id) = 0;           // slot 4
    virtual bool IsCompleted(UnlockType type, s16 id) = 0;          // slot 5
    virtual bool IsUsed(int book, int page, int goal) = 0;          // slot 6
    virtual bool IsUnlocked(int book, int page, int goal) = 0;      // slot 7
    virtual bool IsCompleted(int book, int page, int goal) = 0;     // slot 8
    virtual void GrantUnlock(UnlockType type, s16 id) = 0;          // slot 9
    virtual s16 GetStatus(UnlockType type, s16 id) = 0;             // slot 10
    virtual void SetStatus(UnlockType type, s16 id, s16 status) = 0; // slot 11
    virtual bool IsRecentlyUnlocked(UnlockType type, s16 id) = 0;   // slot 12
    virtual void SetRecentlyUnlocked(UnlockType type, s16 id, bool recent) = 0; // slot 13
    virtual void DoStream(ReconBuffer *buffer, int version) = 0;    // slot 14
    virtual s16 TryEvaluateGoals(s16 book) = 0;                     // slot 15
    virtual void PlanMade(s16 plan) = 0;                            // slot 16
    virtual void ResourceHarvested(s16 resource) = 0;               // slot 17
    virtual bool AreAnyMotivesLocked() = 0;                         // slot 18
    virtual bool IsMotiveUnlocked(int motive) = 0;                  // slot 19
    virtual void OpenAllBooksAndPages() = 0;                        // slot 20
};

// Wii: GoalUnlock. One status byte per book, page and goal (-1 unused, 0 locked, 1 unlocked,
// 3 completed; GrantUnlock moves a goal from 1 to 2), then motive bits from 0x60. The last
// byte marks a save written by the current version: DoStream sets it before writing.
class GoalUnlock : public IGoalUnlock {
public:
    s8 mStatus[0x80]; // 0x04
    s16 field_0x84;   // 0x84  constant 2 of the global file's table 0x13C, 30 without it

    virtual void ClearGoalsAndUnlocks();                   // 0x1EF7A8
    virtual int GetUnlockCount(UnlockType type);           // 0x24A8F8
    virtual bool IsUsed(UnlockType type, s16 id);          // 0x24A958
    virtual bool IsLocked(UnlockType type, s16 id);        // 0x24AA50
    virtual bool IsUnlocked(UnlockType type, s16 id);      // 0x24AAF8
    virtual bool IsCompleted(UnlockType type, s16 id);     // 0x24AC28
    virtual bool IsUsed(int book, int page, int goal);     // 0x24A9C8
    virtual bool IsUnlocked(int book, int page, int goal); // 0x24ABA8
    virtual bool IsCompleted(int book, int page, int goal); // 0x24ACE0
    virtual void GrantUnlock(UnlockType type, s16 id);     // 0x24AE80
    virtual s16 GetStatus(UnlockType type, s16 id);        // 0x24AD80
    virtual void SetStatus(UnlockType type, s16 id, s16 status); // 0x24ADF0
    virtual bool IsRecentlyUnlocked(UnlockType type, s16 id);    // 0x24AF58
    virtual void SetRecentlyUnlocked(UnlockType type, s16 id, bool recent); // 0x24AF60
    virtual void DoStream(ReconBuffer *buffer, int version); // 0x24A828
    virtual s16 TryEvaluateGoals(s16 book);                // 0x1EFC80
    virtual void PlanMade(s16 plan);                       // 0x1EFD98
    virtual void ResourceHarvested(s16 resource);          // 0x1F0010
    virtual bool AreAnyMotivesLocked();                    // 0x24AF68
    virtual bool IsMotiveUnlocked(int motive);             // 0x24AFA8
    virtual void OpenAllBooksAndPages();                   // 0x1F0198
    virtual ~GoalUnlock();                                 // 0x24A7F8, slot 21

    static int GetUnlockIndex(UnlockType type, s16 id); // 0x1EFB40
    // TryEvaluateGoals returns what these return; the names are the Wii's.
    s16 CheckBook1();     // 0x1F03D0
    s16 CheckBook2();     // 0x1F0DF0
    s16 CheckBook3();     // 0x1F1698
    s16 CheckBook4();     // 0x1F1D90
    s16 CheckBook5();     // 0x1F22D8
    s16 CheckBook6();     // 0x1F2D90
    s16 CheckMiscGoals(); // 0x1F36C8
    // Wii: GetUnlockIndex(int, int, int), inlined on PS2. -1 for a page or goal means the book
    // or the page itself.
    static int GetUnlockIndex(int book, int page, int goal)
    {
        if (book < 0 || book >= 6)
            return -1;
        if (page < -1 || page >= 3)
            return -1;
        if (goal < -1 || goal >= 4)
            return -1;
        if (goal == -1) {
            if (page == -1)
                return book;
            return 6 + book * 3 + page;
        }
        return 0x18 + book * 12 + page * 4 + goal;
    }
};
STATIC_ASSERT(GoalUnlock_size, sizeof(GoalUnlock) == 0x88);

// Inline in ~Neighborhood, which stores the vptr (0x4BC0B0) and nothing else: Neighborhood.cpp
// defines GOALUNLOCK_DTOR_INLINE as inline. GoalUnlock.cpp has the out-of-line copy.
#ifdef GOALUNLOCK_DTOR_INLINE
GOALUNLOCK_DTOR_INLINE GoalUnlock::~GoalUnlock()
{
}
#endif

#endif
