// Part of AptCIH.cpp on Wii: the clip's _x, _y and the like. Kept apart for its jump tables.
#include "AptCIH.h"
#include "Apt.h"
#include "_Apt.h"

extern "C" {
float sinf(float x);
float cosf(float x);
float acosf(float x);
double fmod(double x, double y);
}

// A bare sqrt.s, as in AptCIH.cpp.
static inline float AptSqrt(float x)
{
    float result;
    __asm__("sqrt.s %0,%1" : "=f"(result) : "f"(x));
    return result;
}

// AptCIH::GetVectorLength's body, which the game inlines in setProceduralProperty.
static inline float getVectorLength(const AptMatrix *matrix)
{
    if (matrix->b == 0.0f && matrix->c == 0.0f)
        return matrix->a;
    return AptSqrt(matrix->a * matrix->a + matrix->b * matrix->b);
}

float AptCIH::GetProceduralProperty(AptProceduralProperty property)
{
    AptRect rect;
    switch (property) {
    case AptProceduralProperty_Width:
        getBoundingRect(&rect);
        return rect.x2 - rect.x1 >? 0.0f;
    case AptProceduralProperty_Height:
        getBoundingRect(&rect);
        return rect.y2 - rect.y1 >? 0.0f;
    case AptProceduralProperty_Rotation: {
        if (mRotation)
            return *mRotation;
        if (mMatrix.b == 0.0f && mMatrix.c == 0.0f)
            return 0.0f;
        float angle = acosf(GetCosAngle(&mMatrix)) * 57.29578f;
        if (mMatrix.b < 0.0f)
            return -angle;
        return angle;
    }
    // BUG: once a rotation is set, the scales are divided by the angle and not by its cosine.
    case AptProceduralProperty_XScale:
        if (mMatrix.b == 0.0f && mMatrix.c == 0.0f)
            return mMatrix.a * 100.0f;
        if (mRotation)
            return mMatrix.a / acosf(GetCosAngle(&mMatrix)) * 100.0f;
        return mMatrix.a / GetCosAngle(&mMatrix) * 100.0f;
    case AptProceduralProperty_YScale:
        if (mMatrix.b == 0.0f && mMatrix.c == 0.0f)
            return mMatrix.d * 100.0f;
        if (mRotation)
            return mMatrix.d / acosf(GetCosAngle(&mMatrix)) * 100.0f;
        return mMatrix.d / GetCosAngle(&mMatrix) * 100.0f;
    case AptProceduralProperty_X:
        return mMatrix.tx;
    case AptProceduralProperty_Y:
        return mMatrix.ty;
    case AptProceduralProperty_Alpha:
        return mColorTransform.mMul[0] * 100.0f;
    case AptProceduralProperty_Red:
        return mColorTransform.mAdd[1] * 255.0f;
    case AptProceduralProperty_Green:
        return mColorTransform.mAdd[2] * 255.0f;
    case AptProceduralProperty_Blue:
        return mColorTransform.mAdd[3] * 255.0f;
    case AptProceduralProperty_Visible:
        return mVisible;
    }
    return -1.0f;
}

// changed says that a script did it.
// NON_MATCHING: 14 of 492 words differ, in the rotated halves of two cases. In Width the last two
// products are made in the other order; in Height the game keeps the scale in f2 and ours in f12,
// which moves the cosine and the sine. Tried: every mix, in each case, of locals of the function
// or of the case for the length, cosine and sine, their order, the scale as one variable or two,
// the factors' order and the stores' order; also the divisions in place and GetVectorLength with
// one return. What did matter: scale starts at 0 before the test, one variable holds the old and
// new cosine, and which case shares the function's length and sine.
#ifdef NON_MATCHING
void AptCIH::setProceduralProperty(AptProceduralProperty property, float value, bool changed)
{
    AptRect rect;
    float length;
    float sine;
    switch (property) {
    case AptProceduralProperty_Width: {
        setASChanged(changed != 0);
        if (value < 0.0f)
            break;
        if (value == 0.0f)
            value = 0.0001f;
        getBoundingRect(&rect);
        float width = rect.x2 - rect.x1;
        if (width == 0.0f)
            break;
        float scale = 0.0f;
        if (mMatrix.b == 0.0f && mMatrix.c == 0.0f) {
            scale = value / width;
            if (scale < 0.0001f)
                scale = 0.0001f;
            scale = mMatrix.a * scale * 100.0f;
            if (scale < 1.1322573f)
                scale = 1.1322573f;
            setProceduralProperty(AptProceduralProperty_XScale, scale, true);
        } else {
            float length = getVectorLength(&mMatrix);
            float cosine = mMatrix.a / length;
            float sine = mMatrix.b / length;
            float scale = mMatrix.a / cosine + (value - width) / width;
            if (scale < 1.1322573f)
                scale = 1.1322573f;
            mMatrix.b = sine * scale;
            mMatrix.a = cosine * scale;
        }
        break;
    }
    case AptProceduralProperty_Height: {
        setASChanged(changed != 0);
        if (value < 0.0f)
            break;
        if (value == 0.0f)
            value = 0.0001f;
        getBoundingRect(&rect);
        float height = rect.y2 - rect.y1;
        if (height == 0.0f)
            break;
        float scale = 0.0f;
        if (mMatrix.b == 0.0f && mMatrix.c == 0.0f) {
            scale = value / height;
            if (scale < 0.0001f)
                scale = 0.0001f;
            scale = mMatrix.d * scale * 100.0f;
            if (scale < 1.1322573f)
                scale = 1.1322573f;
            setProceduralProperty(AptProceduralProperty_YScale, scale, true);
        } else {
            length = getVectorLength(&mMatrix);
            float cosine = mMatrix.a / length;
            float sine = mMatrix.b / length;
            float scale = mMatrix.d / cosine + (value - height) / height;
            if (scale < 1.1322573f)
                scale = 1.1322573f;
            mMatrix.d = scale * cosine;
            mMatrix.c = scale * -sine;
        }
        break;
    }
    case AptProceduralProperty_Rotation: {
        setASChanged(changed != 0);
        // BUG: fmod's result is dropped, so only one turn is taken off.
        if (value > 180.0f || value < -180.0f)
            fmod(value, 360.0);
        if (value > 180.0f)
            value -= 360.0f;
        if (!mRotation)
            mRotation = (float *)gpNonGCPoolManager->Allocate(sizeof(float));
        *mRotation = value;
        value *= 0.017453291f;
        float cosine = GetCosAngle(&mMatrix);
        float xScale = mMatrix.a / cosine;
        float yScale = mMatrix.d / cosine;
        cosine = cosf(value);
        float sine = sinf(value);
        mMatrix.a = xScale * cosine;
        mMatrix.b = xScale * sine;
        mMatrix.c = yScale * -sine;
        mMatrix.d = yScale * cosine;
        break;
    }
    case AptProceduralProperty_XScale:
        setASChanged(changed != 0);
        value *= 0.01f;
        if (mMatrix.b == 0.0f && mMatrix.c == 0.0f) {
            mMatrix.a = value;
        } else {
            length = getVectorLength(&mMatrix);
            sine = mMatrix.b / length;
            float cosine = mMatrix.a / length;
            mMatrix.a = value * cosine;
            mMatrix.b = value * sine;
        }
        break;
    case AptProceduralProperty_YScale:
        setASChanged(changed != 0);
        value *= 0.01f;
        if (mMatrix.b == 0.0f && mMatrix.c == 0.0f) {
            mMatrix.d = value;
        } else {
            float length = getVectorLength(&mMatrix);
            float sine = mMatrix.b / length;
            float cosine = mMatrix.a / length;
            mMatrix.d = value * cosine;
            mMatrix.c = value * -sine;
        }
        break;
    case AptProceduralProperty_X:
        setASChanged(changed != 0);
        mMatrix.tx = value;
        break;
    case AptProceduralProperty_Y:
        setASChanged(changed != 0);
        mMatrix.ty = value;
        break;
    case AptProceduralProperty_Alpha:
        setASChanged(changed != 0);
        if (value < 0.0f)
            mColorTransform.mMul[0] = 0.0f;
        else
            mColorTransform.mMul[0] = value * 0.01f;
        break;
    case AptProceduralProperty_Red:
        mColorTransform.mAdd[1] = value * (1.0f / 255.0f);
        break;
    case AptProceduralProperty_Green:
        mColorTransform.mAdd[2] = value * (1.0f / 255.0f);
        break;
    case AptProceduralProperty_Blue:
        mColorTransform.mAdd[3] = value * (1.0f / 255.0f);
        break;
    case AptProceduralProperty_Visible:
        mVisible = value > 0.5;
        break;
    }
}
#endif
