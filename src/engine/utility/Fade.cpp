#include "engine/utility/Fade.h"
#include "common/EVec3Length.h"
#include "common/EVecMath.h"
#include "engine/graphics/EInstance.h"

// The library's, called for real: under its own name GCC turns fabsf into abs.s.
f32 CallFabsf(f32 x) __asm__("fabsf"); // 0x35D6E8

void PyramidFade::SetEnabled(bool enabled) {
    if (enabled != mEnabled) {
        mEnabled = enabled;
        DeriveDepthData();
    }
}

void PyramidFade::Setup(const EVec3 &eye, const EVec3 *corners)
{
    mEye = eye;
    EVec3 first = corners[1] - eye;
    EVec3 second = corners[2] - eye;
    EVec3 base = Cross(first, second);
    Normalize(base);
    mBase.SetPlane(EVec4(base.x, base.y, base.z, Dot(-eye, base)));
    EVec3 right = Cross(base, second);
    Normalize(right);
    mRight.SetPlane(EVec4(right.x, right.y, right.z, Dot(-eye, right)));
    EVec3 up = corners[3] - eye;
    EVec3 top = Cross(right, up);
    Normalize(top);
    mTop.SetPlane(EVec4(top.x, top.y, top.z, Dot(-eye, top)));
    EVec3 side = first - second;
    EVec3 back = Cross(base, side);
    Normalize(back);
    mBack.SetPlane(EVec4(back.x, back.y, back.z, Dot(-corners[1], back)));
    EVec3 left = Cross(first, base);
    Normalize(left);
    mLeft.SetPlane(EVec4(left.x, left.y, left.z, Dot(-eye, left)));
    for (int i = 0; i < 2; i++)
        field_0xb0[i] = (corners[0][i] + corners[1][i]) * 0.5f;
    DeriveDepthData();
}

void PyramidFade::DeriveDepthData()
{
    EBound3 box(0.0f);
    EVec4 plane(mBack.mPlane);
    const f32 *values = &plane.x;
    for (int i = 0; i < 2; i++) {
        if (values[i] > 0.0f) {
            field_0xe0[i] = &(&box.mMin.x)[i] - &box.mMin.x;
            field_0xc0[i] = 1.0f;
        } else {
            field_0xe0[i] = &(&box.mMax.x)[i] - &box.mMin.x;
            field_0xc0[i] = -1.0f;
        }
        field_0xb8[i] = -field_0xc0[i] * field_0xb0[i];
    }
    if (!mEnabled) {
        field_0xc0[0] = 0.0f;
        field_0xb8[0] = 1.0f;
    }
}

bool PyramidFade::IsOutsideFadeVolume(EInstance *instance, const EBound3 &box) const
{
    if (mInterestFade == 0)
        return true;
    if (mInterestFade == 1 && instance && instance != (EInstance *)-1 && instance->HasInteractions())
        return true;
    if (mTop.IsOutside(box) || mBase.IsOutside(box))
        return true;
    if (mPointTest) {
        const f32 *corners = &box.mMin.x;
        bool beyondX = corners[field_0xe0[0]] * field_0xc0[0] + field_0xb8[0] > 0.0f;
        bool beyondY = corners[field_0xe0[1]] * field_0xc0[1] + field_0xb8[1] > 0.0f;
        bool beyondLeft = mLeft.IsOutside(box);
        bool beyondRight = mRight.IsOutside(box);
        bool isFirst = instance == (EInstance *)mObject;
        bool isSecond = instance == (EInstance *)mContainer;
        f32 depth = Mag(mSimPos - mEye);
        bool behind = Mag(mEye - box.Center()) > depth * 1.1f;
        return beyondX || beyondY || beyondLeft || beyondRight || isFirst || isSecond || behind;
    }
    return mBack.IsOutside(box) || mLeft.IsOutside(box) || mRight.IsOutside(box) || instance == (EInstance *)mObject ||
           instance == (EInstance *)mContainer;
}

#ifdef NON_MATCHING
// 7 of 107 words differ, all one instruction: the game clears center.z before it reads
// field_0x24. Tried: two separate tests, a local zero, the difference written out, through
// operator- and through a reference, and other ways to build the centre.
f32 TrapezoidFade::CalcAlpha(const EBound3 &box)
{
    if (!mEnabled)
        return 1.0f;
    if (mDirty)
        Setup();
    EVec3 center(box.Center());
    if (!field_0x68) {
        center.z = 0.0f;
        const EVec3 &origin = field_0x24;
        center = EVec3(center.x - origin.x, center.y - origin.y, -origin.z);
    }
    f32 most = -100.0f;
    for (int i = 0; i < mNumPlanes; i++) {
        const EVec4 &plane = mPlanes[i];
        f32 distance = center.x * plane.x + center.y * plane.y + center.z * plane.z + plane.w - field_0x54;
        if (distance > most)
            most = distance;
    }
    f32 alpha = most * field_0x58;
    if (alpha >= field_0x5c)
        alpha = 1.0f;
    else if (alpha < field_0x60)
        alpha = field_0x64;
    return alpha;
}
#endif

static inline const f32 &At(const EVec3 &v, int i)
{
    return (&v.x)[i];
}

bool LineFade::IsLineIntersected(const EBound3 &box) const
{
    for (int i = 0; i < 3; i++) {
        int j = (i + 1) % 3;
        int k = (i + 2) % 3;
        f32 inverse = At(mInverse, i);
        if (inverse > 0.0f) {
            f32 t = (At(box.mMin, i) - At(mStart, i)) * inverse;
            if (t >= 0.0f && t <= 1.0f) {
                f32 a = At(mStart, j) + t * At(mDirection, j);
                f32 b = At(mStart, k) + t * At(mDirection, k);
                if (a >= At(box.mMin, j) && a <= At(box.mMax, j) && b >= At(box.mMin, k) && b <= At(box.mMax, k))
                    return true;
            }
        } else {
            f32 t = (At(box.mMax, i) - At(mStart, i)) * inverse;
            if (t >= 0.0f && t <= 1.0f) {
                f32 a = At(mStart, j) + t * At(mDirection, j);
                f32 b = At(mStart, k) + t * At(mDirection, k);
                if (a >= At(box.mMin, j) && a <= At(box.mMax, j) && b >= At(box.mMin, k) && b <= At(box.mMax, k))
                    return true;
            }
        }
    }
    return false;
}

void HeightFade::Setup(const EVec3& pos) {
    f32 height = pos.z;

    mHeight = height;
    mFade = 0.0f;
    if (height < 2.5f) {
        mFade = 1.0f;
    } else if (height < 3.0f) {
        mFade = 1.0f - (height - 2.5f) / 0.5f;
    }
}

void HeightFade::SetCeilingForceInvisible(bool on) {
    mCeilingForceInvisible = on;
}

void LineFade::Setup(const EVec3 &start, const EVec3 &end)
{
    mStart = start;
    mEnd = end;
    mTarget = end;
    mDirection = end - start;
    for (int i = 0; i < 3; i++)
        mInverse[i] = CallFabsf(mDirection[i]) > 5e-6f ? 1.0f / mDirection[i] : 10000.0f;
    if (!mEnabled) {
        mInverse.Set(10000.0f, 10000.0f, 10000.0f);
        mTarget.x = -10000.0f;
        mTarget.y = -10000.0f;
    }
}

// Parked: 14 of 92 words differ, all in the subtraction. The game loads all of the end before the
// start and points at mInverse first; ours takes turns. Tried: mTarget for mEnd, references to
// either, a copy with a subtraction after it (13), pointers to both vectors (12, 11 with the copy),
// three locals, the loop with references and with a local value.
#ifdef NON_MATCHING
void LineFade::SetEnabled(bool enabled)
{
    if (mEnabled == enabled)
        return;
    mEnabled = enabled;
    mTarget = mEnd;
    mDirection = mEnd - mStart;
    for (int i = 0; i < 3; i++)
        mInverse[i] = CallFabsf(mDirection[i]) > 5e-6f ? 1.0f / mDirection[i] : 10000.0f;
    if (!mEnabled) {
        mInverse.Set(10000.0f, 10000.0f, 10000.0f);
        mTarget.x = -10000.0f;
        mTarget.y = -10000.0f;
    }
}
#endif

EVec3 HeightFade::GenerateAdjustedInterestPt(const EVec3 &eye, EVec3 target)
{
    EVec3 direction = target - eye;
    Normalize(direction);
    direction *= 3.5f;
    EVec3 near = eye + direction;
    EVec3 adjusted = near * mFade + target * (1.0f - mFade);
    return adjusted;
}
