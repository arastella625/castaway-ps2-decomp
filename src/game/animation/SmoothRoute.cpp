#include "game/animation/SmoothRoute.h"

#include "game/animation/SAnimator2.h"
#include "game/simulator/core2/cXPerson.h"

SmoothRouteInterpolator::SmoothRouteInterpolator(SAnimator2 *animator)
    : mAnimator(animator), mTester(0), mUnsmoothed(eastl::allocator("EASTL vector"))
{
    mTester = new SmoothRouteTester(mAnimator);
}

SmoothRouteInterpolator::~SmoothRouteInterpolator()
{
    if (mTester) {
        delete mTester;
        mTester = 0;
    }
}

inline bool SmoothRouteInterpolator::CanPlace(EVec2 &point)
{
    return !cXPerson::GetStaticCollisionGrid()->PointIsWithinImpassableRect(
        SmoothRouteTester::GetFTilePt(point));
}

// Eleven samples over a fifth of the way, from a tenth before `start`.
static inline EVec2 AddEVec2(const EVec2 &a, const EVec2 &b)
{
    return EVec2(a.x + b.x, a.y + b.y);
}

bool SmoothRouteInterpolator::ClearPathBetweenEndPoints(EVec2 &from, EVec2 &to, f32 start)
{
    EVec2 delta(to.x - from.x, to.y - from.y);
    f32 begin = (start >? 0.1f) - 0.1f;
    for (int i = 0; i <= 10; i++) {
        f32 t = begin + i * 0.02f;
        EVec2 point = AddEVec2(from, EVec2(t * delta.x, t * delta.y));
        if (!CanPlace(point))
            return false;
    }
    return true;
}

void SmoothRouteInterpolator::SmoothRouteList(TileList *route)
{
    SmoothRouteList(route, mUnsmoothed, mAnimator->GetMinMovementIndex());
}

// A route point is in sixteenths of a tile.
EVec2 SmoothRouteInterpolator::ConvertFTilePtToEVec2(FTilePt &tile)
{
    return EVec2(tile.mX * 0.0625f, tile.mY * 0.0625f);
}

bool SmoothRouteInterpolator::SmoothThisSegment(int index)
{
    int count = mUnsmoothed.size();
    for (int i = 0; i < count; i++) {
        if (mUnsmoothed[i] == index)
            return false;
    }
    return true;
}

SmoothRouteTester::SmoothRouteTester(SAnimator2 *animator) : mAnimator(animator)
{
}

SmoothRouteTester::~SmoothRouteTester()
{
    mAnimator = 0;
}

FTilePt SmoothRouteTester::GetFTilePt(EVec2 &point)
{
    FTilePt tile;
    int x = (int)(point.x * 16.0f);
    int y = (int)(point.y * 16.0f);
    tile.mX = x;
    tile.mY = y;
    return tile;
}

EVec2 SmoothRouteTester::ConvertFTilePtToEVec2(FTilePt &tile)
{
    return EVec2(tile.mX * 0.0625f, tile.mY * 0.0625f);
}

// To more than -pi, up to pi.
void SmoothRouteTester::FixAngle(f32 &angle)
{
    while (angle > 3.141592741f)
        angle -= 6.283185482f;
    while (angle <= -3.141592741f)
        angle += 6.283185482f;
}

static inline FTilePt *CopyTiles(FTilePt *first, FTilePt *last, FTilePt *result)
{
    for (; first != last; ++first, ++result)
        *result = *first;
    return result;
}

// eastl::vector's, with the copy a loop, because a tile point has members of its own.
inline FTilePt *TileList::erase(FTilePt *position)
{
    FTilePt *const next = position + 1;
    if (next < mpEnd)
        CopyTiles(next, mpEnd, position);
    --mpEnd;
    return position;
}

// Drops the points that lie on a near enough straight and clear line between their neighbours.
void SmoothRouteInterpolator::TrimNearLinearSegments(int start, TileList *route)
{
    int count = route->size();
    FTilePt *tiles = route->begin();
    int middle = start + 1;
    int next = start + 2;
    int removed[28];
    int numRemoved = 0;
    while (next < count - 1) {
        EVec2 from = ConvertFTilePtToEVec2(tiles[start]);
        EVec2 point = ConvertFTilePtToEVec2(tiles[middle]);
        EVec2 to = ConvertFTilePtToEVec2(tiles[next]);
        if (ShouldRemoveMiddle(from, point, to)) {
            removed[numRemoved++] = middle;
            middle++;
            next++;
        } else {
            tiles[middle] = SmoothRouteTester::GetFTilePt(point);
            start = middle;
            middle = next;
            next++;
        }
    }
    for (int i = numRemoved - 1; i >= 0; i--)
        route->erase(&tiles[removed[i]]);
}

extern "C" f32 atan2f(f32 y, f32 x);

// Walks the route from `start` with the Sim's own turning speed; the points it can't pass that
// way go into `skip` and keep their corner.
bool SmoothRouteTester::MomentumSmooth(TileList *route, eastl::vector<int, eastl::allocator> &skip, int start)
{
    int last = (int)route->size() - 1;
    if (last - start < 2)
        return false;
    EVec2 from = ConvertFTilePtToEVec2((*route)[start]);
    EVec2 to = ConvertFTilePtToEVec2((*route)[start + 1]);
    EVec2 delta = to - from;
    f32 direction = atan2f(-delta.y, delta.x);
    FixAngle(direction);
    for (int i = start + 1; i < last - 1; i++) {
        from = ConvertFTilePtToEVec2((*route)[i]);
        to = ConvertFTilePtToEVec2((*route)[i + 1]);
        delta = to - from;
        bool ok = true;
        direction = SimulateWalk(from, to, direction, 0.1f, ok);
        if (!ok) {
            skip.push_back(i - 1);
            direction = atan2f(-delta.y, delta.x);
        }
    }
    return true;
}
