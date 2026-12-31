#ifndef GAME_ANIMATION_SMOOTHROUTE_H
#define GAME_ANIMATION_SMOOTHROUTE_H

#pragma interface

#include "common/EVec2.h"
#include "common/eastl.h"
#include "common/types.h"
#include "game/simulator/core/cXObject.h"

class SAnimator2;
class TileList;

// Wii: CCollisionGrid, which tiles can't be walked on. Only the test the route smoother makes.
class CCollisionGrid {
public:
    bool PointIsWithinImpassableRect(const FTilePt &point); // 0x247168
};

// Wii: SmoothRouteTester, what walks a candidate route ahead of the Sim. PS2 vtable 0x4A7AA0.
class SmoothRouteTester {
public:
    SAnimator2 *mAnimator; // 0x00
    // vtable pointer         0x04

    SmoothRouteTester(SAnimator2 *animator); // 0x123440
    virtual ~SmoothRouteTester();            // 0x123458

    static FTilePt GetFTilePt(EVec2 &point);                // 0x123498
    EVec2 ConvertFTilePtToEVec2(FTilePt &tile);             // 0x1235E8
    static void FixAngle(f32 &angle);                       // 0x123618
    // Walks from one point to the next. Returns the facing at the end; `ok` turns 0 when the Sim
    // can't turn fast enough or meets something.
    f32 SimulateWalk(EVec2 &from, EVec2 &to, f32 direction, f32 step, bool &ok); // 0x115728
    bool CanPlace(EVec2 &point); // Wii: a function of its own, inlined on PS2
    // Wii's name. Radians per second for the turn on the way; `ok` turns 0 when it's too sharp.
    f32 GetAngularVelocity(f32 speed, f32 distance, f32 turn, bool &ok); // 0x1234F0
    bool MomentumSmooth(TileList *route, eastl::vector<int, eastl::allocator> &skip, int start); // 0x1154F0
};

// Wii: SmoothRouteInterpolator, what turns a route of tile points into one a Sim can walk
// without stopping at every corner. PS2 vtable 0x4A8928.
class SmoothRouteInterpolator {
public:
    SAnimator2 *mAnimator;      // 0x00
    SmoothRouteTester *mTester; // 0x04
    // The route points that keep their corner, because the tester hit something there.
    eastl::vector<int, eastl::allocator> mUnsmoothed; // 0x08
    // vtable pointer              0x18

    SmoothRouteInterpolator(SAnimator2 *animator); // 0x122FF8
    virtual ~SmoothRouteInterpolator();            // 0x123058

    bool CanPlace(EVec2 &point);
    bool ClearPathBetweenEndPoints(EVec2 &from, EVec2 &to, f32 start); // 0x123120
    void SmoothRouteList(TileList *route);                             // 0x1232E0
    EVec2 ConvertFTilePtToEVec2(FTilePt &tile);                        // 0x1233C8
    bool SmoothThisSegment(int index);                                 // 0x1233F8
    bool ShouldRemoveMiddle(EVec2 &from, EVec2 &middle, EVec2 &to);    // 0x1151F0
    // Wii's names.
    bool ClearPathBetweenEndPointsApproximateTest(EVec2 &from, EVec2 &to, f32 step); // 0x1153A8
    EVec2 MoveMiddlePoint(EVec2 &from, EVec2 &middle, EVec2 &to);  // 0x114F18
    EVec2 FindIntermediateUnitVector(EVec2 &from, EVec2 &to);      // 0x123230
    void TrimNearPoints(int start, TileList *route);                   // 0x114A68
    void TrimNearLinearSegments(int start, TileList *route);           // 0x114D48
    void TrimTileList(int start, TileList *route)
    {
        TrimNearPoints(start, route);
        TrimNearLinearSegments(start, route);
    }
    void SmoothRouteList(TileList *route, eastl::vector<int, eastl::allocator> &skip, int start)
    {
        skip.clear();
        TrimTileList(start, route);
        mTester->MomentumSmooth(route, skip, start);
    }
};

#endif
