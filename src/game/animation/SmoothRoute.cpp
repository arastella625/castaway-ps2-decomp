#include "game/animation/SmoothRoute.h"

#include "common/FastSqrt.h"

#include "game/animation/SAnimator2.h"
#include "game/simulator/core2/cXPerson.h"

extern "C" f32 atan2f(f32 y, f32 x);
extern "C" f32 acosf(f32 x);
extern "C" f32 cosf(f32 x);
extern "C" f32 sinf(f32 x);

// Wii: EVec2's MagnitudeSquared, Magnitude and Normalize, and two of its operators.
static inline f32 MagnitudeSquared(const EVec2 &v)
{
    return v.x * v.x + v.y * v.y;
}

static inline f32 Magnitude(const EVec2 &v)
{
    return fastsqrtf(MagnitudeSquared(v));
}

static inline void Normalize(EVec2 &v)
{
    f32 length = MagnitudeSquared(v);
    length = fastsqrtf(length);
    if (length != 0.0f)
        v /= length;
}

static inline EVec2 operator-(const EVec2 &v)
{
    return EVec2(-v.x, -v.y);
}

static inline EVec2 operator*(f32 s, const EVec2 &v)
{
    return EVec2(s * v.x, s * v.y);
}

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

EVec2 SmoothRouteInterpolator::FindIntermediateUnitVector(EVec2 &from, EVec2 &to)
{
    EVec2 middle = from + -to;
    if (MagnitudeSquared(from) > 0.0f)
        Normalize(middle);
    return middle;
}

// Half a tile towards the inside of the corner, if a Sim could stand there and at the next point: then
// a tenth of a tile is what the point moves, if a Sim could walk on from it.
EVec2 SmoothRouteInterpolator::MoveMiddlePoint(EVec2 &from, EVec2 &middle, EVec2 &to)
{
    EVec2 in = middle - from;
    EVec2 out = to - middle;
    EVec2 unit = FindIntermediateUnitVector(in, out);
    if (MagnitudeSquared(unit) > 0.0f) {
        EVec2 point;
        point = middle + unit * 0.5f;
        if (CanPlace(point)) {
            Normalize(in);
            point = middle + in;
            if (CanPlace(point)) {
                point = middle + unit * 0.1f;
                EVec2 delta = point - from;
                f32 direction = atan2f(-delta.y, delta.x);
                SmoothRouteTester::FixAngle(direction);
                bool ok = true;
                mTester->SimulateWalk(point, to, direction, 0.2f, ok);
                if (ok)
                    return point;
            }
        }
        return middle;
    }
    return middle;
}

// Under 6 degrees the point can go if the line past it is clear; over 45 it moves inwards.
bool SmoothRouteInterpolator::ShouldRemoveMiddle(EVec2 &from, EVec2 &middle, EVec2 &to)
{
    EVec2 in = middle - from;
    EVec2 out = to - middle;
    f32 inLength = Magnitude(in);
    f32 outLength = Magnitude(out);
    f32 start = inLength / (inLength + outLength);
    in /= inLength;
    out /= outLength;
    f32 angle = acosf(in.x * out.x + in.y * out.y);
    if (angle < 0.104719765f && ClearPathBetweenEndPoints(from, to, start))
        return true;
    if (ClearPathBetweenEndPointsApproximateTest(from, to, 0.25f))
        return true;
    if (angle > 0.7853982f)
        middle = MoveMiddlePoint(from, middle, to);
    return false;
}

bool SmoothRouteInterpolator::ClearPathBetweenEndPointsApproximateTest(EVec2 &from, EVec2 &to, f32 step)
{
    EVec2 delta = to - from;
    f32 length = Magnitude(delta);
    int count = (int)(length / step);
    delta /= length;
    for (int i = 1; i < count; i++) {
        EVec2 point = from + (i * step) * delta;
        if (!CanPlace(point))
            return false;
    }
    return true;
}

inline bool SmoothRouteTester::CanPlace(EVec2 &point)
{
    return !cXPerson::GetStaticCollisionGrid()->PointIsWithinImpassableRect(GetFTilePt(point));
}

// The turn as a chord of the circle to walk: the distance over the chord gives the radius.
f32 SmoothRouteTester::GetAngularVelocity(f32 speed, f32 distance, f32 turn, bool &ok)
{
    f32 chord = 1.0f - cosf(turn + turn);
    if (!(chord > 0.01f))
        return 6.2831855f;
    f32 radius =
        distance / fastsqrtf(chord + chord);
    f32 most = 6.2831855f;
    f32 least = 3.1415927f;
    f32 rate =
        speed / radius;
    if (rate > most) {
        ok = false;
        return rate;
    }
    if (rate < least)
        return least;
    return rate + 0.1f;
}

f32 SmoothRouteTester::SimulateWalk(EVec2 &from, EVec2 &to, f32 direction, f32 step, bool &ok)
{
    f32 speed = mAnimator->GetMovementVelocityFromStyle((SAnimator2::eWalkRunStyle)mAnimator->mWalkRunStyle) * mAnimator->GetTrackScaleVelocityFactor();
    speed *= 0.0625f;
    EVec2 pos(from);
    EVec2 whole = to - from;
    f32 facing = direction;
    FixAngle(facing);
    EVec2 left = to - pos;
    f32 target = atan2f(-left.y, left.x);
    FixAngle(target);
    f32 turn = target - facing;
    FixAngle(turn);
    bool canTurn = true;
    f32 rate = GetAngularVelocity(speed, Magnitude(whole), turn, canTurn);
    if (!canTurn) {
        ok = false;
        return facing;
    }
    f32 sign = 0.0f;
    f32 distance = step * speed;
    f32 most = sign;
    if (turn != 0.0f) {
        most = step * rate;
        if (turn < 0.0f)
            sign = -1.0f;
        else
            sign = 1.0f;
    }
    f32 remaining = turn;
    while (true) {
        if (Magnitude(left) < distance && distance > 0.0f) {
            pos.x = to.x;
            pos.y = to.y;
            break;
        }
        pos.x += cosf(facing) * distance;
        pos.y += sinf(-facing) * distance;
        if (!CanPlace(pos)) {
            ok = false;
            break;
        }
        if (CallFabsf(remaining) <= most)
            facing = target;
        else
            facing += sign * most;
        FixAngle(facing);
        remaining = target - facing;
        FixAngle(remaining);
        if (remaining < 0.0f)
            sign = -1.0f;
        else
            sign = 1.0f;
        left = to - pos;
        target = atan2f(-left.y, left.x);
        FixAngle(target);
    }
    return facing;
}

#ifdef NON_MATCHING
// Merges points less than three sixteenths of a tile apart. 99 of 185 words: the game keeps an
// offset into the route for each of the four points and we keep one pointer. Tried: indexing
// `tiles` from i (99), a running pointer (167) and the route's operator[].
void SmoothRouteInterpolator::TrimNearPoints(int start, TileList *route)
{
    int count = route->size();
    int left = count;
    FTilePt *tiles = route->begin();
    int removed[28];
    int numRemoved = 0;
    FTilePt *tile = tiles + start;
    for (int i = start; i < count - 1; i++, tile++) {
        if (left <= 3)
            break;
        EVec2 from = ConvertFTilePtToEVec2(tile[0]);
        EVec2 to = ConvertFTilePtToEVec2(tile[1]);
        EVec2 delta = to - from;
        if (Magnitude(delta) < 0.1875f) {
            EVec2 middle = 0.5f * (from + to);
            if (i > start && i + 2 < count - 1) {
                EVec2 before = ConvertFTilePtToEVec2(tile[-1]);
                EVec2 after = ConvertFTilePtToEVec2(tile[2]);
                middle = MoveMiddlePoint(before, middle, after);
            }
            tile[1] = SmoothRouteTester::GetFTilePt(middle);
            removed[numRemoved++] = i;
            left--;
        }
    }
    for (int j = numRemoved - 1; j >= 0; j--)
        route->erase(&tiles[removed[j]]);
}
#endif
