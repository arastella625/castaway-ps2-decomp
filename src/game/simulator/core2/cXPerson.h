#ifndef GAME_SIMULATOR_CORE2_CXPERSON_H
#define GAME_SIMULATOR_CORE2_CXPERSON_H

// The vtable stays an external symbol, so the rebuild links to the game's copy.
#pragma interface

#include "game/simulator/core/Motives.h"
#include "common/types.h"
#include "common/EVec3.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core/Lot.h"

class Neighbor;

// Wii: TreeReturnCode. 64 bits on PS2: it's stored with sd.
typedef long TreeReturnCode;

class cXPerson;

// Wii: Queue<cXPerson *, 24>, the Sims waiting for a routing turn.
class RoutingQueue {
public:
    cXPerson *mItems[24]; // 0x00
    u32 mHead;            // 0x60
    u32 mTail;            // 0x64

    bool Enqueue(cXPerson *const &person)
    {
        if (mTail - mHead < 24) {
            mItems[mTail % 24] = person;
            mTail++;
            return true;
        }
        return false;
    }
    cXPerson *&Peek(u32 index) { return mItems[(mHead + index) % 24]; }
    bool Dequeue(cXPerson *&person)
    {
        if (mHead < mTail) {
            person = mItems[mHead % 24];
            mHead++;
            return true;
        }
        return false;
    }
    bool Contains(cXPerson *const &person) const
    {
        for (u32 i = mHead; i < mTail; i++) {
            if (mItems[i % 24] == person)
                return true;
        }
        return false;
    }
    // Wii: Queue<cXPerson *, 24>::Remove. The first match and everything after it move up one.
    void Remove(cXPerson *const &person)
    {
        bool found = false;
        for (u32 i = mHead; i < mTail; i++) {
            if (mItems[i % 24] == person)
                found = true;
            if (found && i < mTail - 1)
                mItems[i % 24] = mItems[(i + 1) % 24];
        }
        if (found)
            mTail--;
    }
};

// Wii: RouteGoal, one place a route may end, 16 bytes. Most fields aren't named yet.
struct RouteGoal {
    u32 field_0x0[3];
    s16 mObjectID; // 0x0c  the chair there (IsPersonSittingOnChairGoal), 0 for none; name ours
};

// Wii: XRoute, 0xA8 bytes on PS2. Made in GotoRoutingSlot and kept in the Sim's route list.
class XRoute {
public:
    static eastl::vector<class PenaltyRect, eastl::allocator> s_objPartition; // 0x510580  Wii's name
    static void DeallocateAllPathData(); // 0x1CF158
    eastl::vector<RouteGoal, eastl::allocator> mGoals; // 0x00
    RoutingSlot mSlot;   // 0x10  a copy of the slot it routes to; Wii: GetRoutingSlot
    cXObject *mDest;     // 0x4c  Wii: GetDest
    cXObject *mStart;    // 0x50  the Sim, Wii: GetStart
    int mCurrentGoal;    // 0x54  -1 none, Wii: HasCurrentGoal
    int field_0x58;      // 0x58
    int mTrapCount;      // 0x5c  Wii: SetTrapCount
    int mWaitStartTicks; // 0x60  Wii: GetWaitStartTicks
    FTilePt mLastLocation; // 0x64  Wii: GetLastLocation, where the Sim was when last trapped
    cXPortal *mCurPortal; // 0x6c  Wii: GetCurPortal
    FTilePt mStartPt;    // 0x70  Wii: GetStartPt
    int mExitDirFlag;    // 0x78  Wii: GetExitDirFlag
    int mValid;          // 0x7c  Wii: GetValid
    cXObject *field_0x80; // 0x80  whose place on a goal tile counts as free
    cXObject *mMovingPerson; // 0x84  the Sim asked to move, Wii: GetMovingPerson
    int mMoveSuccess;    // 0x88  Wii: GetMoveSuccess
    int mResult;         // 0x8c  Wii: GetResult and SetResult
    s16 mBlockingObjectID; // 0x90  Wii: GetBlockingObjectID
    int field_0x94;      // 0x94
    int field_0x98;      // 0x98
    s16 field_0x9c;      // 0x9c  person data 0x20 takes it on arrival
    int field_0xa0;      // 0xa0  0x30 when made
    int field_0xa4;      // 0xa4

    XRoute(); // 0x1CB1C8
    // A save keeps how many routes a Sim has, not what is in them.
    void DoStream(class ReconBuffer *, int) {}
    XRoute(cXObject *start, cXObject *dest, const RoutingSlot *slot);
    XRoute(const XRoute &other);
    void Construct(cXObject *start, cXObject *dest, const RoutingSlot *slot);
    RoutingSlot *GetRoutingSlot();
    bool HasCurrentGoal();
    RouteGoal *GetCurrentGoal();
    void BuildGoalList();          // 0x1CC218
    void SetStartPt(const FTilePt &point) { mStartPt = point; } // Wii's name
    int FindPath(class TileList &path, int limit); // 0x1CC350  Wii's name
    void ChooseStartingPoint();    // 0x1CD978  Wii's name
    int EvalTileForGoal(FTilePt &tile, int direction); // 0x1CAF08  Wii's name
    void ConstructGoals();         // 0x1CDBE0  Wii's name
    int IsPersonSittingOnChairGoal(cXPerson *person);
    int GetResult() const { return mResult; }
    int GetExitDirFlag() const { return mExitDirFlag; }
    int ShouldIgnore(cXObject *object); // 0x1CB268  Wii's name
};

// Wii: ActionQueue, a Queue<Interaction, 12>: a ring of twelve actions.
class ActionQueue {
public:
    Interaction mActions[12]; // 0x000
    u32 mHead;                // 0x300
    u32 mTail;                // 0x304

    u32 Count() const { return mTail - mHead; }
    Interaction *At(u32 index) { return &mActions[(mHead + index) % 12]; }
    // Wii's name. The check does nothing in this build, but the game still reads the count here
    // (RemoveAction, ActionSkipped).
    Interaction *Peek(u32 index)
    {
        if (index < Count())
            ;
        return At(index);
    }
    // An int: the game hands back its flag without making it a bool first.
    int IsVisibleAction(const Interaction &action) const; // 0x1DC4D8
    // 1 when the index is in the queue. The HUD drops the action or shows its new icon.
    int SetIconObject(cXObject *object, u32 index); // 0x1A6238
    // Wii keeps these two as functions; PS2 inlines them in SetIconObject.
    inline void RemoveActionFromHUD(int index);
    inline void AddActionToHUD(int index);
    inline void SendActionToSimSwitcher(int index);
    bool Remove(u32 index);                          // 0x1A69B0, Wii: Queue::Remove
    bool UpdateAction(u32 index);                    // 0x1A6550, Wii's name
    void EnableHUDAccess();                          // 0x1A6CC8, Wii's name
    // Wii's name, inlined on PS2.
    inline void DisableHUDAccess();
    void SendAllActionsToSimSwitcher();              // 0x1A6E58, Wii's name
    int CountVisible()
    {
        s16 lastGroup = 0;
        int visible = 0;
        for (int index = 0; index < (int)Count(); index++) {
            Interaction *queued = At(index);
            if (IsVisibleAction(*queued)) {
                int group = queued->field_0x30;
                if (lastGroup != group) {
                    visible++;
                    lastGroup = group;
                }
            }
        }
        return visible;
    }
    // The body of IsVisibleAction, which AddAction's second loop has inlined.
    int IsVisibleInline(Interaction &action)
    {
        int shown = 0;
        if (action.GetIconObject())
            shown = !action.GetHidden() ? 1 : 0;
        if (shown && action.GetContinuation()) {
            if (Count() == 0)
                return 0;
            if (&action != At(0))
                shown = 0;
        }
        return shown;
    }
    // Wii: ActionQueue(), and Queue<Interaction, 12>() inside it.
    ActionQueue()
    {
        mTail = 0;
        mHead = 0;
        mHudOff = 1;
    }
    u8 mHudOff;               // 0x308  cleared whenever the HUD exists
    u8 field_0x309;           // 0x309  0xff when the HUD goes; Wii the same
    u8 pad_0x30a[2];

    // Wii: Queue<Interaction, 12>::Insert. Later actions move back one place.
    bool QueueInsert(const Interaction &action, u32 index)
    {
        if (Count() < 12) {
            u32 i = mTail;
            while (mHead + index < i) {
                mActions[i % 12] = mActions[(i - 1) % 12];
                i--;
            }
            mActions[i % 12] = action;
            mTail++;
            return true;
        }
        return false;
    }
    // Wii: Queue<Interaction, 12>::Remove. The later actions move up; from the front, the head moves on.
    bool QueueRemove(u32 index, u32 count)
    {
        if (index == 0) {
            mHead += count;
            return true;
        }
        u32 first = mHead + index;
        if (first + count <= mTail) {
            u32 to = first;
            for (u32 left = Count() - index - count; left; left--) {
                mActions[to % 12] = mActions[(to + count) % 12];
                to++;
            }
            mTail -= count;
            return true;
        }
        return false;
    }
    int Insert(const Interaction &action, u32 index);
    u32 FindVisualInsertGUID(u32 index) const;
    bool Peek(u32 index, Interaction &action) const
    {
        if (index >= mTail - mHead)
            return false;
        action = mActions[(mHead + index) % 12];
        return true;
    }
};

// Wii: MotiveInc, one change to a motive over time. It has a destructor that does nothing.
class MotiveInc {
public:
    int mMotive; // 0x00
    f32 mDelta;  // 0x04
    f32 mLimit;  // 0x08

    ~MotiveInc() {}
    inline void DoStream(class ReconBuffer *buffer, int version); // cXPersonRecordStream.cpp
};

// The Sim's animator, SAnimator2 in game/animation: only the slot ParticleEffect calls.
class PersonAnimatorVirtuals {
public:
    virtual void Slot0();
    virtual int Initialize(cXPerson *person); // Wii SAnimator2 slot 1
    virtual void Slot2();
    virtual void Slot3();
    virtual void Reset();      // Wii SAnimator2 slot 4
    virtual void ResetSuits(); // Wii SAnimator2 slot 5
    virtual void Slot6();
    virtual void ForceLocation(); // Wii SAnimator2 slot 7
    virtual long TryAnimate(StackElem *elem, const AnimateNewParam *param); // Wii SAnimator2 slot 8
    virtual void Slot9();
    virtual int Slot10();
    virtual void Slot11Offset(f32 x, f32 y, f32 direction);
    virtual void BeginFollow(f32 distance); // Wii SAnimator2 slot 12
    virtual int FollowOneStep(); // Wii SAnimator2 slot 13
    virtual int EndFollow(); // Wii SAnimator2 slot 14
    virtual int IsFollowing(); // Wii SAnimator2 slot 15: GotoRoutingSlot drops the result
    virtual int IsInterruptable(); // Wii SAnimator2 slot 16
    virtual void Slot17();
    virtual void ReconStream(ReconBuffer *buffer, int version); // slot 18, cXPerson::ReconStream
    virtual void Slot19();
    virtual void SetPixelated(int pixelated); // Wii SAnimator2 slot 20
    virtual void Slot21();
    virtual void Slot22();
    virtual void Slot23();
    virtual void Slot24();
    virtual void Slot25();
    virtual void Slot26();
    virtual void Slot27();
    virtual void Slot28();
    virtual void Slot29();
    virtual void Slot30();
    virtual void Slot31();
    virtual int PlayEffect(u32 a, u32 b);
    virtual void SetIdleInitialized(bool a); // Wii SAnimator2 slot 33
    virtual f32 GetRealDir();                // Wii SAnimator2 slot 34
    virtual int SetAwareOfObject(cXObject *object);        // Wii SAnimator2 slot 35. Not void: the vtable load
    // goes to v1, which a void virtual puts in v0 (cXPerson::SetAwareOfObject).
    virtual int SetAwareOfObjectKilled(cXObject *object);  // Wii SAnimator2 slot 36
    virtual int ClearAwareOfObject(cXObject *object);      // Wii SAnimator2 slot 37
};

// GCC 2.95 puts the vtable pointer after a class's own data, so the data goes in a derived class
// to keep the pointer at 0, where the game has it.
class PersonAnimator : public PersonAnimatorVirtuals {
public:
    u8 pad_0x4[0xc4];
    f32 mDirection; // 0xc8  Wii +0xc0: setAnimationDirectionToPersonDirection stores here
    u8 pad_0xcc[0x598];
    u8 field_0x664; // 0x664  Routing_Waiting clears it (Wii +0x656)
    u8 pad_0x665[0xf];
    class CasSimDescription *mNonCostumedSimDescription; // 0x674  Wii +0x660

    f32 getPersonDirection(); // 0x11D2B0
    EVec3 GetEngineFormatPos(); // 0x11FA30  Wii SAnimator2's; SocialModeInteractor::Update
    // Wii: a function, inlined on PS2 (cXPerson::Turn).
    void setAnimationDirectionToPersonDirection() { mDirection = getPersonDirection(); }
};

// Wii: ObjectRecord, 12 bytes, pushed by GosubObjectTree: the object whose tree the Sim runs,
// the Sim's stack depth then, and whether the action's icon was set to the object.
// GetControllingObject reads the first word of the last one.
struct ObjectRecord {
    cXObject *mObject; // 0x0
    int mStackSize;    // 0x4
    int mSetIcon;      // 0x8  a bool stored as a word on PS2 (a byte on Wii)

    inline void DoStream(class ReconBuffer *buffer, int version); // cXPersonRecordStream.cpp
};

// Wii: ScoredInteraction, something the Sim could do and how much it wants to. ScoreInteractions
// fills it; names ours.
struct ScoredInteraction {
    f32 mScore;             // 0x00
    int mTreeTabIndex;      // 0x04
    Behavior *mBehavior;    // 0x08  the object's
    u32 mGUID;              // 0x0c  word 7 of the object's definition
    s16 mObjectID;          // 0x10
    s16 mCheckTreeID;       // 0x12  the entry's
    s16 mPrefixCheckTreeID; // 0x14  the tree table's, 0 when there is none to run
    BitFlags<u16> mFlags;   // 0x16  0 a join, 1 auto first select, 2 its check tree allowed it, 3 the prefix did
};

// A Sim. The fields are the ones InterpValue reads.
class cXPerson : public cXObject {
public:
    cXPerson(ObjSelector *selector, ObjectModule *module); // 0x1A7638, by ObjectModule::ConstructObject
    virtual ~cXPerson(); // 0x1A77E0
    virtual void Initialize(); // 0x1A7C80

    virtual int Simulate(int time); // 0x1AD8E0

    Motives mMotives;         // 0x13c  scope 0xe is its mMotives at 0x180, read through GetMotive
    eastl::vector<MotiveInc, eastl::allocator> mMotiveIncs; // 0x200
    class MotiveCurveSet *mMotiveCurves; // 0x210  LoadMotiveEffects fills it; name ours
    int field_0x214;          // 0x214  Wii +0x210: when Simulate last ran the motives
    int field_0x218;          // 0x218  Wii +0x214: Reset clears it
    ActionQueue mActionQueue; // 0x21c
    eastl::vector<ObjectRecord, eastl::allocator> mObjectRecords; // 0x528  Wii +0x524
    u32 field_0x538;          // 0x538  IsIdle clears bit 0 of it
    eastl::list<ScoredInteraction, eastl::allocator> mScored; // 0x53c  what TryFindBestAction found. Name ours
    s16 mPersonData[0x24];    // 0x548  scopes 0x12, 0x13 and 0x30 to 0x33
    Neighbor *mNeighbor;      // 0x590
    s16 field_0x594;          // 0x594
    u16 pad_0x596;            // 0x596
    int field_0x598;          // 0x598  Wii: a byte at +0x592; Simulate clears it when the animator lets it
    eastl::vector<FTilePt, eastl::allocator> mPath; // 0x59c  8-byte tile points
    eastl::vector<FTilePt, eastl::allocator> field_0x5ac; // 0x5ac  Wii: a second TileList at +0x5a4
    FTilePt mFollowPoint;     // 0x5bc  where whoever it follows was; FollowIsPathUpdated. Name ours
    // TryFollowSims keeps these from tick to tick. Names ours.
    s16 mFollowTime;          // 0x5c4  one more every 24 ticks
    s16 mFollowTicks;         // 0x5c6
    bool mFollowDone;         // 0x5c8  the tree it runs as it goes said to stop
    s8 mFollowFailures;       // 0x5cc
    eastl::vector<XRoute, eastl::allocator> mRoutes; // 0x5d0  the last is current
    cXObject *mIgnoredObject; // 0x5e0  Wii: IgnoringObject; XRoute::Construct clears it
    u16 mCurrentRoom;         // 0x5e4  Wii +0x5d8: UpdateCurrentRoom
    u16 pad_0x5e6;            // 0x5e6
    int mInRoutingQueue;      // 0x5e8  Wii: a byte at +0x5DA
    int field_0x5ec;          // 0x5ec  Wii: a byte at +0x5DB
    PersonAnimator *mAnimator; // 0x5f0
    s16 mIdleLoopCount;       // 0x5f4
    u16 pad_0x5f6;            // 0x5f6
    u32 pad_0x5f8[7];         // 0x5f8  0x614 bytes in all: ObjectModule::ConstructObject's new

    static int sbAllowingCheckTreeAds;
    static class CCollisionGrid *m_sCollisionGrid; // 0x492304  Wii's name
    static class CCollisionGrid *GetStaticCollisionGrid(); // 0x1DDAC0  Wii's name

    long TryGotoRoutingSlot(StackElem *elem, XPrimParam *primParam);
    long TrySetMotiveDelta(StackElem *elem, XPrimParam *primParam);
    long TryGotoRelative(StackElem *elem, XPrimParam *primParam);
    long TryIdleForInput(StackElem *elem, XPrimParam *primParam);
    int ShouldInterrupt();
    long executeInterruptOnIdlePrimitve(StackElem *elem, s16 *counter, bool allow);
    long GotoRoutingSlot(cXObject *object, const RoutingSlot *slot, int &state);
    int IsModelLoaded();
    bool IsPet(); // 0x1DD450, Wii's name
    bool IsSelectableByPlayer(); // 0x1B0898, Wii's name
    bool IsAtWork();             // 0x1B15B8, Wii's name
    int IsIdle();
    void SetCurrentActionText(const BString2 &text);
    int AddAction(Interaction *action);

    // The routing state machine: each handler returns the next state. bhav.md has the table.
    enum RoutingState {
        kRoutingInitial = 1,
        kRoutingWaitingForPortal,
        kRoutingWalking,
        kRoutingWaitingForSit,
        kRoutingWaitingForStand,
        kRoutingTrapped,
        kRoutingFailed,
        kRoutingSucceeded,
        kRoutingWalkingSucceeded,
        kRoutingWalkingFailed,
        kRoutingWalkTerminated,
        kRoutingFoundPath,
        kRoutingWaiting,
        kRoutingWaitingForPersonToMove,
        kRoutingRouteInvalidatedWhileWalking,
        kRoutingNeedFailureFeedback,
        kRoutingWaitingForFailureFeedback,
        kRoutingFoundGoals,
        kRoutingObjectDeleted,
        kRoutingObjectDeletedWhileWalking
    };
    XRoute *GetCurrentRoute();
    void CleanUpAfterFinishingRoute(RoutingState state);
    int TryRoomRouting(XRoute *route);
    void SetPersonData(int index, s16 value);
    RoutingState Routing_WaitingForPortal(bool &done, TreeReturnCode &code);
    RoutingState Routing_Walking(bool &done, TreeReturnCode &code);
    RoutingState Routing_Waiting(bool &done, TreeReturnCode &code);
    RoutingState Routing_NeedFailureFeedback(bool &done, TreeReturnCode &code);
    RoutingState Routing_Failed(bool &done, TreeReturnCode &code);
    RoutingState Routing_FoundGoals(bool &done, TreeReturnCode &code);
    RoutingState Routing_Initial(bool &done, TreeReturnCode &code);
    // Wii: IsGhost, inlined on PS2: person data 0xC, and bit 2 of the neighbour's word 0x2A.
    // Wii: IgnoringObject, the object a route lets this Sim pass through.
    cXObject *IgnoringObject() { return mIgnoredObject; }
    // Wii: IsChimp and IsBoar, by the Sim's kind.
    bool IsChimp(); // 0x1DD520
    bool IsBoar();  // 0x1DD478
    bool IsGhost() { return mPersonData[0xc] ? ((u16)mNeighbor->mPersonData[0x2a] >> 2) & 1 : 0; }
    // Wii: IsGreen, the same with bit 1 (ESims3DHead::Draw).
    bool IsGreen() { return mPersonData[0xc] ? ((u16)mNeighbor->mPersonData[0x2a] >> 1) & 1 : 0; }
    // Wii: IsInvisible; the bit test is Neighbor::IsInvisible there.
    bool IsInvisible() { return mPersonData[0xc] ? (u16)mNeighbor->mPersonData[0x2a] & 1 : 0; }
    // Wii: GetPersonData. ComputeRect reads 0x21, the Sim's footprint offsets.
    s16 GetPersonData(int index) const { return mPersonData[index]; }
    RoutingState Routing_Succeeded(bool &done, TreeReturnCode &code);
    RoutingState Routing_Trapped(bool &done, TreeReturnCode &code);
    int AskOthersToMove(XRoute *route);
    RoutingState Routing_WaitingForPersonToMove(bool &done, TreeReturnCode &code);
    TreeReturnCode InitRoute(XRoute *route);
    static bool PopFromRoutingQueue(cXPerson *person); // 0x1A9F08
    static RoutingQueue s_RoutingQueue;
    static RoutingQueue s_TrappedQueue; // 0x510160  Wii's name
    static void RemoveAllFromRoutingQueue(cXPerson *person); // 0x1A9C88  Wii's names, both
    static void RemoveAllFromTrappedQueue(cXPerson *person); // 0x1A9DC8
    static int s_nNumRoutedThisFrame;
    static int s_nNumTrappedThisFrame; // 0x50A6DC
    static bool IsRoutingQueueEmpty() { return s_RoutingQueue.mTail == s_RoutingQueue.mHead; }
    // Wii: CanRouteThisFrame, inlined on PS2. One Sim routes a frame, in queue order.
    bool CanRouteThisFrame()
    {
        if (s_nNumRoutedThisFrame < 1 && (IsRoutingQueueEmpty() || this == s_RoutingQueue.Peek(0)))
            return true;
        return false;
    }
    RoutingState Routing_WaitingForStand(bool &done, TreeReturnCode &code);
    RoutingState Routing_WaitingForSit(bool &done, TreeReturnCode &code);
    RoutingState Routing_WalkingSucceeded(bool &done, TreeReturnCode &code);
    RoutingState Routing_WalkingFailed(bool &done, TreeReturnCode &code);
    RoutingState Routing_WalkTerminated(bool &done, TreeReturnCode &code);
    RoutingState Routing_FoundPath(bool &done, TreeReturnCode &code);
    RoutingState Routing_RouteInvalidatedWhileWalking(bool &done, TreeReturnCode &code);
    RoutingState Routing_WaitingForFailureFeedback(bool &done, TreeReturnCode &code);
    RoutingState Routing_ObjectDeleted(bool &done, TreeReturnCode &code);
    RoutingState Routing_ObjectDeletedWhileWalking(bool &done, TreeReturnCode &code);
    int GetIdleState() const { return mPersonData[0]; }
    // Wii: GetIdleState and IsIdling, inlined on PS2. Only a getter that hands on GetPersonData's s16 as an s16
    // leaves the second sign extension the game has (SAnimator2Inlines.h has the same pair).
    s16 GetIdleStateShort() const { return GetPersonData(0); }
    bool IsIdling() const
    {
        bool idle = false;
        if (GetIdleStateShort() == 0 || GetIdleStateShort() == 3)
            idle = true;
        return idle;
    }
    int RunImmediateAction(Interaction *action);
    int MoveOutOfWay(XRoute *route, class TileList &path); // 0x1AC2A0
    int MoveOutOfWay(int priority);
    int GetSimType();
    class CasSimDescription *GetNonCostumedSimDescription(); // 0x1DD8C0
    Interaction *GetCurrentAction();
    void ActionSkipped(const Interaction &action);
    void SetCurrentAction(const Interaction &action); // 0x1DD1D0, Wii's name
    void UpdateCurrentAction(); // 0x1B0BF0, Wii's name
    void CompleteCurrentAction(); // 0x1DD210, Wii's name
    void DeleteTopAction();       // 0x1DD2B8, Wii's name
    u32 GetPendingAction() const { return field_0x538 ? 1 : 0; }


    void ReconStream(ReconBuffer *buffer, int version, bool full); // 0x1ADAD8  Wii's name
    u32 ReconType();

    s16 *GetPersonDataArray() { return mPersonData; }
    // Wii's names: the strongest memory of a Sim of the kind asked for, -1 for none, and its value.
    int GetDominantMemory(cXPerson *person, int kind); // 0x1E06F8
    int GetSimMemory(cXPerson *person, int memory);    // 0x1E0680
    void SetSimMemory(cXPerson *person, int memory, int value); // 0x1E06B8
    void SetAwareOfObject(cXObject *object);
    void SetAwareOfObjectKilled(cXObject *object);
    void ClearAwareOfObject(cXObject *object);
    cXObject *GetControllingObject();
    // Wii: IsCarrying, inlined on PS2: something is in the Sim's first object slot.
    bool IsCarrying() { return GetObjectSlotOutOfLine(0)->mObjectID != 0; }
    bool IsCarryingDCObject();
    bool IsPersonDying();
    void Turn(int a);
    void ForceLocation();
    void Cleanup(cXObject *object); // 0x1B0D68  Wii's name
    inline bool IsRunning(cXObject *object); // cXPersonMotives.cpp, names ours, both
    inline bool IsUsing(cXObject *object);
    void PreSave();
    int UserCanPickup();
    void CalcArmorAgainstDamage(const Weather::DamageEvent &event, Weather::Armor &armor);
    void Place(const FTilePt &tile, int level, cXObject *object, int slot);
    // Wii: ClearIgnoringObject and CountActions, inlined on PS2. CountActions(false) leaves out
    // a pending action.
    void ClearIgnoringObject() { mIgnoredObject = 0; }
    int CountActions(bool all)
    {
        int count = mActionQueue.Count();
        if (!all && field_0x538)
            count--;
        return count;
    }
    Interaction *GetIndAction(int index, bool all); // 0x1DCB40
    int RemoveAction(int id);                       // 0x1AE7C8
    bool CancelAllActions();                        // 0x1AEA10, Wii's name
    bool CancelAllButLastActions();                 // 0x1DCAB8, Wii's name
    virtual int CancelLastAction();                 // the class's one new slot, 0x1c8
    void StackJustPopped(); // 0x1B0978
    long FollowGetRoutingSlot(StackElem *elem, XPrimParam *param, cXObject *object, RoutingSlot **slot); // 0x1A8F08  Wii's name
    int FollowIsPathUpdated(cXObject *object); // 0x1A9108  Wii's names, both
    long TestAutonomy(bool &full);              // 0x1AFA38
    void CleanupMotiveStatics(); // 0x1A7130  Wii's name
    static void InitializeMotiveStatics(); // 0x1A6F90  Wii's name
    void LoadMotiveEffects();                       // 0x1A7238
    void Reset(bool a);
    int GosubObjectTree(cXObject *object, s16 *params, s16 treeID, bool setIcon);
    void PostLoad(int a, Globs::TransitionType type);
    void ApplyDamage(const Weather::DamageEvent &event, s16 scale);
    void SetIdlePlayerSimAutonomous();
    // Wii's name. Declared for HUDTarget::UpdateActivePlayer.
    void AttachToHUD(bool attach); // 0x1DCFE8
    long TryElement(StackElem *elem, s16 opcode, XPrimParam *param);
    // The Sim's own primitives, named from Wii's TryElement, whose cases are in the same order.
    long TryChangeSuit(StackElem *elem, XPrimParam *param);          // 0x1AEC30, opcode 6
    long TryGosubFoundAction(StackElem *elem);                       // 0x1A85E0, opcode 0x1E
    long TryLookTowards(StackElem *elem, XPrimParam *param);         // 0x1A8770, opcode 0x16
    long TryFindBestAction(StackElem *elem, XPrimParam *param);      // 0x1AF6B0, opcode 3
    long TryIdleAnimate(StackElem *elem, XPrimParam *param);         // 0x1AF460, opcode 0x40
    long TryTestInteractingWith(StackElem *elem, XPrimParam *param); // 0x1DCCA8, opcode 0x25
    long TrySocialMode(StackElem *elem, XPrimParam *param);          // 0x1DCEB0, opcode 0x3E
    long TryFollowSims(StackElem *elem, XPrimParam *param);          // 0x1A9228, opcode 0x47
    // Wii: UpdateCurrentRoom. PS2 has it as a function (0x1DCCF0, which PostLoad calls) and
    // inlined into Place, so the inline body has its own name. Leaving a room with nobody left
    // in it turns its overhead lights off; entering one turns them on.
    void UpdateCurrentRoom();
    void UpdateCurrentRoomInline()
    {
        u16 room = GetRoom();
        if (room != mCurrentRoom) {
            RoomManager *manager = RoomManager::GetRoomManager();
            Room *oldRoom = 0;
            Room *newRoom = 0;
            if (VALIDROOMID(mCurrentRoom))
                oldRoom = manager->GetRoom(mCurrentRoom);
            if (VALIDROOMID(room))
                newRoom = manager->GetRoom(room);
            mCurrentRoom = room;
            if (oldRoom != 0 && oldRoom->GetPeopleCount() == 0)
                oldRoom->SetOverheadLights(false);
            if (newRoom != 0)
                newRoom->SetOverheadLights(true);
        }
    }
    Neighbor *GetNeighbor() const { return mNeighbor; }
    s16 GetNeighborID() const { return mPersonData[12]; }
    void *GetSimDescription() { return mSelector->mSimDescription; }
    f32 GetMotive(int index);
    void SetMotive(int index, f32 value); // 0x1DCA88, Wii's name
    f32 *GetMotiveRef(int index);
    static void DeleteCollisionGrid(); // 0x1DDB08
    static bool isValidPersonDataField(s16 index);                   // 0x1DDA78
    static int TranslasteToNewPersonDataIndex(int index, bool toNew); // 0x1DDAA8
    static int TranslasteToOldPersonDataIndex(int index, bool toOld); // 0x1B1710
    // Wii: the old person data index of each new one, -1 for none (0x492350).
    static s8 sOldPersondataIndexArray[];
    // Copies the person data to (toPerson) or from an array in the old order.
    void UpdatetoNewPersonData(s16 *data, bool toPerson);             // 0x1DD9C8
    // Wii: the selected flag, bit 1 of the object's flags (0x1DCF70).
    int IsSelected();
    // Wii: a Sim gaining or losing its hilite attaches to or leaves the HUD (0x1DCEF8).
    void SetHilite(int hilite);
    // Wii: whether this is the player's primary Sim; which is -1 or 0 to ask at all (0x1DCF80).
    bool IsPrimarySim(int which);
    void SendActionQueueToSimSwitcher();                              // 0x1DD060
    cXObject *GetCurrentInteractionStackObject();                     // 0x1DCBE0
    // The Sim the current action's icon object is, or null.
    cXPerson *GetInteractionPerson();                                 // 0x1DCC30
    // Wii: InvalidateRoutes, called for each Sim by ObjectModule::InvalidateAllRoutes.
    void InvalidateRoutes(); // 0x1DD5E0
    Motives *GetMotives() { return &mMotives; }
    void SetNeighbor(Neighbor *neighbor); // 0x1DD3D8
    bool IsSleeping();                    // 0x1DD3F8
    // Wii's names. Fewer interactions to pick from the worse the lowest motive is.
    void SimMotives();                      // 0x1ADD48
    void CalcHappy();                       // 0x1ADF30
    static int sUseScalingInteractionRange; // 0x492328
    static int sDumpTFBA;                   // 0x49232C  Wii's names, two of the debug cheats
    static s16 sDumpTFBACount;              // 0x492330
    int CalcInteractionRandCount();         // 0x1B0238
    void GatherInteractions(cXObject *object, class InteractionList &list, class ObjTestSim &sim, bool force); // 0x1AFB60
    typedef eastl::list<ScoredInteraction, eastl::allocator> ScoredList;
    // Wii's names.
    void ScoreInteractions(cXObject *object, class InteractionList &list, ScoredList &scored,
                           class ObjTestSim &sim, f32 score);                   // 0x1AFD28
    ScoredInteraction *SelectInteraction(ScoredList &scored, bool &again); // 0x1B0390
    bool IsDog();                         // 0x1DD4D0
    bool IsCat();                         // 0x1DD4F8
    bool IsMale();                        // 0x1DD550
    bool IsFemale();                      // 0x1DD590
    bool IsAdult();                       // 0x1DD5D8
    ServiceNPCData *GetServiceNPC() { return mSelector->mServiceNPC; }
    // IsMale's body, defined in cXPerson.cpp: IsFemale inlines it.
    inline bool IsMaleInline();
};

// Wii core2: one 3-bit memory out of a word that packs several.
int GetIndividualMemory(int memories, int index); // 0x1E0668

#endif
