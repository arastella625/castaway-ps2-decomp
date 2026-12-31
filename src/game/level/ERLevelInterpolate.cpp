#include "game/level/ERLevel.h"
#include "game/level/LightingEntry.h"

void InterpolateSkyLights(f32 amount, const Level::LightingSkyLight &a, const Level::LightingSkyLight &b,
                          Level::LightingSkyLight &out);

// 0x18AF88: `out` is the light at `time`, between the row it is in and the next one.
void ERLevel::InterpolateLevelLighting(f32 time, Level::LightingEntry &out)
{
    if (mDayNightLightTable) {
        int current = 0;
        int next = 0;
        mDayNightLightTable->GetIndices(time, mFirstTimeOffset, mSecondTimeOffset, current, next);
        const Level::LightingEntry &a = mDayNightLightTable->mEntries[current];
        const Level::LightingEntry &b = mDayNightLightTable->mEntries[next];
        f32 end = b.mTime;
        if (end < a.mTime)
            end += 24.0f;
        f32 amount =
            (end - time) / (end - a.mTime);
        f32 rest = 1.0f - amount;
        *out.mColor = amount * *a.mColor + rest * *b.mColor;
        out.mIntensity = amount * a.mIntensity + rest * b.mIntensity;
        out.mShade = amount * a.mShade + rest * b.mShade;
        *out.mOutsideColor = amount * *a.mOutsideColor + rest * *b.mOutsideColor;
        out.mOutsideIntensity = amount * a.mOutsideIntensity + rest * b.mOutsideIntensity;
        out.mOutsidePitch = amount * a.mOutsidePitch + rest * b.mOutsidePitch;
        out.mOutsideYaw = amount * a.mOutsideYaw + rest * b.mOutsideYaw;
        *out.mOtherColor = amount * *a.mOtherColor + rest * *b.mOtherColor;
        out.mOtherIntensity = amount * a.mOtherIntensity + rest * b.mOtherIntensity;
        out.mOtherPitch = amount * a.mOtherPitch + rest * b.mOtherPitch;
        out.mOtherYaw = amount * a.mOtherYaw + rest * b.mOtherYaw;
        *out.mAmbientColor = amount * *a.mAmbientColor + rest * *b.mAmbientColor;
        out.mAmbientIntensity = amount * a.mAmbientIntensity + rest * b.mAmbientIntensity;
        out.mPointLightDimmer = amount * a.mPointLightDimmer + rest * b.mPointLightDimmer;
        mPointLightDimmer = out.mPointLightDimmer;
        InterpolateSkyLights(amount, a.mSkyLight, b.mSkyLight, out.mSkyLight);
    }
}
