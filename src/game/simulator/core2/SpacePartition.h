#ifndef GAME_SIMULATOR_CORE2_SPACEPARTITION_H
#define GAME_SIMULATOR_CORE2_SPACEPARTITION_H

#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/core/CCollisionGrid.h"
#include "game/simulator/utility/IRect.h"

typedef eastl::vector<PenaltyRect, eastl::allocator> PenaltyRectList;

// Wii's names for the classes and functions of this file; the fields are ours.

// Wii: RoutingParams, what a route asks for.
class RoutingParams {
public:
    PenaltyRectList *mGoals;     // 0x00  the last one's middle ends the path
    PenaltyRectList *mWalls;     // 0x04  Wii: the partition rectangles, two lists of them
    PenaltyRectList *mObstacles; // 0x08  may be 0
    IPoint mStart;               // 0x0c
    int mNoEndPoint;             // 0x14  nonzero: the path stops at the goal's edge
    int pad_0x18[2];
    int mLimitShape;      // 0x20  Wii: a byte. A free rectangle that is too long is cut down
    int mMaxShape;        // 0x24  to this many times its width
    int mLimitSize;       // 0x28  Wii: a byte
    int mMaxSize;         // 0x2c  the longest side a free rectangle grows to
    int mDefaultPenalty;  // 0x30
    int mSmooth;          // 0x34  Wii: a byte
    CCollisionGrid *mGrid; // 0x38
};

// Wii: ASTNode, one step of the A* search: a goal seen from a free rectangle.
struct ASTNode {
    int mGoal;           // 0x00  in RoutingParams::mGoals, or -1
    int mRect;           // 0x04  in SpacePartition::mFreeRects, or -1
    int mSuccessorCount; // 0x08  -1 before they are counted
    int mFirstSuccessor; // 0x0c  in SpacePartition::mSuccessors
    int mPenalty;        // 0x10
    IPoint mPoint;       // 0x14
    int mParent;         // 0x1c
    f32 mTotalCost;      // 0x20  the sum of the next two
    f32 mCost;           // 0x24  from the start
    f32 mEstimate;       // 0x28  to the goal

    ASTNode(int goal, int rect, int penalty)
        : mGoal(goal), mRect(rect), mSuccessorCount(-1), mFirstSuccessor(-1), mPenalty(penalty)
    {
    }
    bool operator==(const ASTNode &other) const
    {
        return mGoal == other.mGoal && mRect == other.mRect;
    }
};

// Wii: ASTNodeRefList, indices of nodes.
class ASTNodeRefList : public eastl::vector<int, eastl::allocator> {
public:
    ASTNodeRefList() : eastl::vector<int, eastl::allocator>(eastl::allocator()) {}
    int ContainsValue(int value) const
    {
        for (const int *i = begin(); i != end(); ++i) {
            if (value == *i)
                return 1;
        }
        return 0;
    }
    void RemoveValue(int value)
    {
        for (int *i = begin(); i != end(); ++i) {
            if (value == *i) {
                erase(i);
                return;
            }
        }
    }
};

// Wii: SpacePartition. The free floor is cut into rectangles as the search reaches it.
class SpacePartition {
public:
    typedef eastl::vector<ASTNode, eastl::allocator> NodeList;

    const RoutingParams *mParams; // 0x00
    PenaltyRectList *mWalls;      // 0x04  the parameters' two lists
    PenaltyRectList *mObstacles;  // 0x08
    PenaltyRectList mFreeRects;   // 0x0c
    int field_0x1c;               // 0x1c
    ASTNodeRefList mGoalNodes;    // 0x20
    ASTNodeRefList mStartNodes;   // 0x30
    ASTNodeRefList mSuccessors;   // 0x40
    NodeList mNodes;              // 0x50  0 is the start and 1 the goal

    SpacePartition(); // 0x1BACE8
    void Init(const RoutingParams *params); // 0x1BD740
    void Clear();                           // 0x1BB550
    void Deallocate();                      // 0x1BB738
    int FindInterfaceRect(int first, int second, IRect *result);
    void FindInterfaceRect(const ASTNode *first, const ASTNode *second, IRect *result); // 0x1E0330
    // The middle of the edge the two nodes' rectangles share.
    IPoint FindInterfacePoint(const ASTNode *first, const ASTNode *second); // 0x1BABA8
    int GetIntersectingFreeRect(const IRect *rect)
    {
        for (PenaltyRect *i = mFreeRects.begin(); i != mFreeRects.end(); ++i) {
            if (rect->mTop < i->mBottom && rect->mBottom > i->mTop && rect->mLeft < i->mRight &&
                rect->mRight > i->mLeft)
                return i - mFreeRects.begin();
        }
        return -1;
    }
    // A wall if there is one, else the last obstacle found.
    const PenaltyRect *GetIntersectingPartitionRect(const IRect *rect); // 0x1BAD48
    ASTNode *GetNode(int index); // 0x1E0428
    // Its body, where the game has it inlined.
    ASTNode *GetNodeInline(int index)
    {
        if (index < 0 || (u32)index >= mNodes.size())
            return 0;
        return &mNodes[index];
    }
    f32 EstimateDistanceToGoal(int node);                 // 0x1BAEA8
    f32 MeasureDistance(int from, int to, IPoint *point); // 0x1BAFE8
    void GetTerminals(int *start, int *goal)
    {
        *start = 0;
        *goal = 1;
    }
    int CountSuccessors(int node); // 0x1BB1E0
    int GetNthSuccessor(int node, int n)
    {
        int count = CountSuccessors(node);
        if (n < 0 || n >= count)
            return -1;
        ASTNode *from = GetNodeInline(node);
        if (!from)
            return -1;
        return mSuccessors[from->mFirstSuccessor + n];
    }
    int ExpandRect(PenaltyRect *rect);        // 0x1BB940
    void BuildSpatialSuccessorList(int node); // 0x1BBF60
};

#endif
