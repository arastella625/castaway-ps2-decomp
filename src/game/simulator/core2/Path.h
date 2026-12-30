#ifndef GAME_SIMULATOR_CORE2_PATH_H
#define GAME_SIMULATOR_CORE2_PATH_H

#include "game/simulator/core2/SpacePartition.h"

// Wii: Path, the route finder: an A* search over rectangles of free floor, then smoothing.
// Field names ours.
class Path {
public:
    typedef eastl::vector<IPoint, eastl::allocator> PointList;

    const RoutingParams *mParams; // 0x00
    ASTNodeRefList mNodePath;     // 0x04  goal to start
    ASTNodeRefList mRectPath;     // 0x14  start to goal, one node per rectangle
    PointList mPoints;            // 0x24
    int mState;                   // 0x34  0 done, 1 searching, 2 smoothing, -1 empty
    int mSteps;                   // 0x38
    ASTNodeRefList mOpen;         // 0x3c
    ASTNodeRefList mClosed;       // 0x4c
    int mStart;                   // 0x5c
    int mGoal;                    // 0x60
    int mCurrent;                 // 0x64
    int mGoalIndex;               // 0x68  the goal the search ended at
    int mSmoothPass;              // 0x6c

    static SpacePartition fSpacePartition; // 0x510508  Wii's name

    void InitPath(const RoutingParams *params); // 0x1BDE18
    int InitAST();                              // 0x1BC6E8
    int OpenANode();                            // 0x1BC8A0
    int DoOneSmooth();                          // 0x1BD0B8
    int FindSmallestOpenNode();                 // 0x1BDF90
    static void DeallocateAllPathData();        // 0x1E0470
};

#endif
