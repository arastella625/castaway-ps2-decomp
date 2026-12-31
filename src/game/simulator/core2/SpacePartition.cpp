#include "game/simulator/core2/SpacePartition.h"

#include "common/FastSqrt.h"

extern int s_useGrid; // 0x492408

SpacePartition::SpacePartition()
    : mFreeRects(eastl::allocator()), mNodes(eastl::allocator())
{
}

void SpacePartition::FindInterfaceRect(const ASTNode *first, const ASTNode *second, IRect *result)
{
    *result = mFreeRects[first->mRect];
    IRect other = mFreeRects[second->mRect];
    other.Inflate(1, 1);
    result->Inflate(1, 1);
    result->Intersect(&other, result);
}

IPoint SpacePartition::FindInterfacePoint(const ASTNode *first, const ASTNode *second)
{
    IPoint point;
    IRect rect;
    rect = mFreeRects[first->mRect];
    IRect other = mFreeRects[second->mRect];
    other.Inflate(1, 1);
    rect.Inflate(1, 1);
    rect.Intersect(&other, &rect);
    point.mX = (rect.mRight + rect.mLeft) / 2;
    point.mY = (rect.mBottom + rect.mTop) / 2;
    return point;
}

const PenaltyRect *SpacePartition::GetIntersectingPartitionRect(const IRect *rect)
{
    if (s_useGrid)
        return mParams->mGrid->GetIntersectingRect(rect);
    const PenaltyRect *found = 0;
    PenaltyRect *i;
    for (i = mWalls->begin(); i != mWalls->end(); ++i) {
        if (rect->mTop < i->mBottom && rect->mBottom > i->mTop && rect->mLeft < i->mRight &&
            rect->mRight > i->mLeft) {
            found = i;
            if (i->mPenalty == 0x7fffffff)
                return i;
        }
    }
    if (!mObstacles)
        return found;
    for (i = mObstacles->begin(); i != mObstacles->end(); ++i) {
        if (rect->mTop < i->mBottom && rect->mBottom > i->mTop && rect->mLeft < i->mRight &&
            rect->mRight > i->mLeft) {
            found = i;
            if (i->mPenalty == 0x7fffffff)
                return i;
        }
    }
    return found;
}

ASTNode *SpacePartition::GetNode(int index)
{
    return GetNodeInline(index);
}

f32 SpacePartition::EstimateDistanceToGoal(int node)
{
    if ((u32)node <= 1)
        return 0.0f;
    ASTNode *from = GetNodeInline(node);
    if (!from)
        return 0.0f;
    if (from->mGoal < 0 || (u32)from->mGoal >= mParams->mGoals->size())
        return 0.0f;
    if (from->mRect < 0 || (u32)from->mRect >= mFreeRects.size())
        return 0.0f;
    const PenaltyRect &goal = (*mParams->mGoals)[from->mGoal];
    f32 x = (goal.mLeft + goal.mRight) / 2 - from->mPoint.mX;
    f32 y = (goal.mTop + goal.mBottom) / 2 - from->mPoint.mY;
    return fastsqrtf(x * x + y * y);
}

// From one node to the next: the length in a straight line and one more, times the mean of their penalties.
// The point is where the path crosses into the second node's rectangle.
f32 SpacePartition::MeasureDistance(int from, int to, IPoint *point)
{
    ASTNode *first = GetNodeInline(from);
    ASTNode *second = GetNodeInline(to);
    if (!first || !second)
        return 0.0f;
    if (from == 0) {
        int goal = second->mGoal;
        if (goal < 0 || (u32)goal >= mParams->mGoals->size())
            return 0.0f;
        const PenaltyRect &rect = (*mParams->mGoals)[goal];
        *point = first->mPoint;
        return rect.mPenalty;
    }
    if (to == 1)
        return 0.0f;
    if (first->mRect == second->mRect)
        *point = first->mPoint;
    else
        *point = FindInterfacePoint(first, second);
    f32 x = point->mX - first->mPoint.mX;
    f32 y = point->mY - first->mPoint.mY;
    return (fastsqrtf(x * x + y * y) + 1.0f) * ((first->mPenalty + second->mPenalty + 2) >> 1);
}

int SpacePartition::CountSuccessors(int node)
{
    ASTNode *from = GetNodeInline(node);
    if (!from)
        return 0;
    if (from->mSuccessorCount == -1) {
        from->mSuccessorCount = 0;
        from->mFirstSuccessor = mSuccessors.size();
        if (node == 0) {
            for (int *i = mStartNodes.begin(); i != mStartNodes.end(); ++i) {
                if (*i != -1) {
                    mSuccessors.push_back(*i);
                    from->mSuccessorCount++;
                }
            }
        } else if (node != 1) {
            BuildSpatialSuccessorList(node);
            from = GetNodeInline(node);
            if (mGoalNodes.ContainsValue(node)) {
                from->mSuccessorCount++;
                mSuccessors.push_back(1);
            }
            if (mStartNodes.ContainsValue(node)) {
                for (int *i = mGoalNodes.begin(); i != mGoalNodes.end(); ++i) {
                    if (*i != -1) {
                        ASTNode *goal = GetNodeInline(*i);
                        if (goal && goal->mRect == from->mRect && goal->mGoal == from->mGoal) {
                            from->mSuccessorCount++;
                            mSuccessors.push_back(*i);
                        }
                    }
                }
            }
        }
    }
    return from->mSuccessorCount;
}

// Nodes 0 and 1 are the start and the goal. Each goal rectangle then gets two more, one to
// arrive at it and one to leave the start straight for it.
void SpacePartition::Init(const RoutingParams *params)
{
    mParams = params;
    mWalls = params->mWalls;
    mObstacles = params->mObstacles;
    Clear();
    {
        IPoint start = mParams->mStart;
        PenaltyRect rect(start.mX, start.mY, start.mX + 1, start.mY + 1, 0);
        ExpandRect(&rect);
        mFreeRects.push_back(rect);
        ASTNode first(-1, mFreeRects.size() - 1, 0);
        mNodes.push_back(first);
        ASTNode second(-1, -1, 0);
        mNodes.push_back(second);
    }
    for (PenaltyRect *i = mParams->mGoals->begin(); i != mParams->mGoals->end(); ++i) {
        mGoalNodes.push_back(-1);
        int *goalNode = mGoalNodes.end() - 1;
        mStartNodes.push_back(-1);
        int *startNode = mStartNodes.end() - 1;
        const PenaltyRect *obstacle = GetIntersectingPartitionRect(i);
        if (obstacle && obstacle->mPenalty == 0x7fffffff)
            continue;
        int index = GetIntersectingFreeRect(i);
        if (index == -1) {
            PenaltyRect grown = *i;
            grown.mPenalty = obstacle ? obstacle->mPenalty : 0;
            if (!ExpandRect(&grown))
                continue;
            mFreeRects.push_back(grown);
            index = mFreeRects.size() - 1;
        }
        ASTNode goal(i - mParams->mGoals->begin(), index, mFreeRects[index].mPenalty);
        mNodes.push_back(goal);
        *goalNode = mNodes.size() - 1;
        ASTNode direct(i - mParams->mGoals->begin(), mNodes[0].mRect, i->mPenalty);
        mNodes.push_back(direct);
        *startNode = mNodes.size() - 1;
    }
}

void SpacePartition::Clear()
{
    mFreeRects.clear();
    mNodes.clear();
    mGoalNodes.clear();
    mStartNodes.clear();
    mSuccessors.clear();
}

typedef eastl::vector<int, eastl::allocator> IntList;

void SpacePartition::Deallocate()
{
    FreeList(mFreeRects);
    FreeList(mNodes);
    FreeList((IntList &)mGoalNodes);
    FreeList((IntList &)mStartNodes);
    FreeList((IntList &)mSuccessors);
}

// Walks around the node's rectangle, one unit outside it: along the top, down the right side,
// back along the bottom and up the left side. Each free rectangle met becomes a successor.
void SpacePartition::BuildSpatialSuccessorList(int node)
{
    ASTNodeRefList &successors = mSuccessors;
    int side = 0;
    ASTNode *from = GetNodeInline(node);
    if (!from)
        return;
    PenaltyRect around = mFreeRects[from->mRect];
    PenaltyRect probe(&around, 0);
    probe.mBottom = probe.mTop;
    probe.mTop = probe.mTop - 1;
    probe.mRight = probe.mLeft + 1;
    while (side < 4) {
        int found = -1;
        IRect hit;
        const PenaltyRect *obstacle = GetIntersectingPartitionRect(&probe);
        if (obstacle && obstacle->mPenalty == 0x7fffffff) {
            hit = *obstacle;
        } else {
            int index = GetIntersectingFreeRect(&probe);
            if (index == -1) {
                PenaltyRect grown = probe;
                // Wii calls this too and does nothing with the answer: an error check whose
                // message is gone.
                if (grown.IsEmpty()) {
                }
                if (ExpandRect(&grown)) {
                    grown.mPenalty = obstacle ? obstacle->mPenalty : mParams->mDefaultPenalty;
                    mFreeRects.push_back(grown);
                    index = mFreeRects.size() - 1;
                } else {
                    ExpandRect(&grown);
                }
            }
            ASTNode next(from->mGoal, index, mFreeRects[index].mPenalty);
            for (ASTNode *i = mNodes.begin(); i != mNodes.end(); ++i) {
                if (*i == next) {
                    found = i - mNodes.begin();
                    break;
                }
            }
            if (found == -1) {
                mNodes.push_back(next);
                found = mNodes.size() - 1;
                from = GetNodeInline(node);
            }
            hit = mFreeRects[mNodes[found].mRect];
        }
        if (found != -1) {
            successors.push_back(found);
            from->mSuccessorCount++;
        }
        switch (side % 4) {
        case 0:
            if (probe.mRight <= around.mRight && hit.mRight < around.mRight) {
                probe.Offset(hit.mRight - probe.mLeft, 0);
            } else {
                probe.Offset(around.mRight - probe.mLeft, 1);
                side++;
            }
            break;
        case 1:
            if (probe.mBottom <= around.mBottom && hit.mBottom < around.mBottom) {
                probe.Offset(0, hit.mBottom - probe.mTop);
            } else {
                probe.Offset(-1, around.mBottom - probe.mTop);
                side++;
            }
            break;
        case 2:
            if (probe.mLeft >= around.mLeft && hit.mLeft > around.mLeft) {
                probe.Offset(hit.mLeft - probe.mLeft - 1, 0);
            } else {
                probe.Offset(around.mLeft - probe.mLeft - 1, -1);
                side++;
            }
            break;
        case 3:
            if (probe.mTop >= around.mTop && hit.mTop > around.mTop) {
                probe.Offset(0, hit.mTop - probe.mTop - 1);
            } else {
                probe.Offset(1, around.mTop - probe.mTop - 1);
                side++;
            }
            break;
        }
    }
}
