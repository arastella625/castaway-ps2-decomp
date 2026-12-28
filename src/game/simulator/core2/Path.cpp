#include "game/simulator/core2/Path.h"

void Path::InitPath(const RoutingParams *params)
{
    mParams = params;
    fSpacePartition.Init(params);
    mNodePath.clear();
    mRectPath.clear();
    mPoints.clear();
    mState = 0;
    mSmoothPass = 0;
    mSteps = 0;
    mGoalIndex = -1;
    if (InitAST())
        mState = 1;
}

int Path::InitAST()
{
    mOpen.clear();
    mClosed.clear();
    fSpacePartition.GetTerminals(&mStart, &mGoal);
    ASTNode *node = fSpacePartition.GetNodeInline(mStart);
    node->mPoint = mParams->mStart;
    f32 estimate = fSpacePartition.EstimateDistanceToGoal(mStart);
    node->mEstimate = estimate;
    node->mCost = 0;
    node->mTotalCost = estimate;
    node->mParent = -1;
    mCurrent = mStart;
    mOpen.push_back(mStart);
    return 1;
}

// One step of the search. 1 when it is over: the goal was reached, or nothing is left open.
int Path::OpenANode()
{
    if (mCurrent == mGoal) {
        while (mCurrent != -1) {
            mNodePath.push_back(mCurrent);
            ASTNode *node = fSpacePartition.GetNodeInline(mCurrent);
            mCurrent = node->mParent;
            if (mGoalIndex == -1 && node->mGoal != -1)
                mGoalIndex = node->mGoal;
        }
        int lastRect = -1;
        for (int i = mNodePath.size() - 1; i >= 0; i--) {
            int index = mNodePath[i];
            ASTNode *node = fSpacePartition.GetNodeInline(index);
            if (node->mRect != -1 && node->mRect != lastRect) {
                mRectPath.push_back(index);
                lastRect = node->mRect;
            }
        }
        for (int j = 0; (u32)j < mRectPath.size(); j++)
            mPoints.push_back(fSpacePartition.GetNodeInline(mRectPath[j])->mPoint);
        if (mRectPath.size() && !mParams->mNoEndPoint) {
            int index = fSpacePartition.GetNodeInline(mNodePath[1])->mGoal;
            IRect goal = (*mParams->mGoals)[index];
            IPoint end;
            end.mX = (goal.mLeft + goal.mRight) / 2;
            end.mY = (goal.mTop + goal.mBottom) / 2;
            mPoints.push_back(end);
        }
        return 1;
    }
    int count = fSpacePartition.CountSuccessors(mCurrent);
    for (int n = 0; n < count; n++) {
        int next = fSpacePartition.GetNthSuccessor(mCurrent, n);
        ASTNode *node = fSpacePartition.GetNodeInline(next);
        IPoint point;
        f32 distance = fSpacePartition.MeasureDistance(mCurrent, next, &point);
        f32 cost = fSpacePartition.GetNodeInline(mCurrent)->mCost + distance;
        if (mClosed.ContainsValue(next)) {
            if (node->mCost <= cost)
                continue;
            mClosed.RemoveValue(next);
        }
        if (mOpen.ContainsValue(next)) {
            if (node->mCost <= cost)
                continue;
        } else {
            mOpen.push_back(next);
        }
        node->mCost = cost;
        node->mPoint = point;
        f32 estimate = fSpacePartition.EstimateDistanceToGoal(next);
        node->mEstimate = estimate;
        node->mTotalCost = node->mCost + estimate;
        node->mParent = mCurrent;
    }
    mOpen.RemoveValue(mCurrent);
    mClosed.push_back(mCurrent);
    if (mOpen.size() == 0)
        return 1;
    mCurrent = FindSmallestOpenNode();
    return 0;
}

int Path::FindSmallestOpenNode()
{
    int index = mOpen[0];
    ASTNode *node = fSpacePartition.GetNodeInline(index);
    f32 lowest = node->mTotalCost;
    int best = 0;
    for (int *i = mOpen.begin() + 1; i != mOpen.end(); ++i) {
        index = *i;
        node = fSpacePartition.GetNodeInline(index);
        if (node->mTotalCost < lowest) {
            lowest = node->mTotalCost;
            best = i - mOpen.begin();
        }
    }
    return mOpen[best];
}

void Path::DeallocateAllPathData()
{
    fSpacePartition.Deallocate();
}
