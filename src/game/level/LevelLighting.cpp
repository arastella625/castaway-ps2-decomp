#include "common/EVec2.h"
#include "game/level/LightingEntry.h"
#include "weather/WeatherManager.h"

// Wii: LevelLightingTuning, the values a designer can put in place of the game's. Only what
// InterpolateToGraySky reads.
class LevelLightingTuning {
public:
    u8 pad_0x0[0x60];
    f32 mSkylightMaxGloomIntensity; // 0x60
    u8 pad_0x64[0x1c];
    f32 mOutsideMaxGloomIntensity;  // 0x80
    u8 pad_0x84[0x24];
    bool mOverride;                 // 0xA8  name ours

    // Wii: ProcessOverride<f>. Without an override, the value in use is written down.
    void ProcessOverride(f32 &value, f32 &tuned)
    {
        if (mOverride)
            value = tuned;
        else
            tuned = value;
    }
    void ProcessOutsideMaxGloomIntensity(f32 &value) { ProcessOverride(value, mOutsideMaxGloomIntensity); }
    void ProcessSkylightMaxGloomIntensity(f32 &value) { ProcessOverride(value, mSkylightMaxGloomIntensity); }
};

extern LevelLightingTuning g_levelLightingTuning; // 0x50BA30, our name

// Wii's name: how bright a colour looks.
static inline f32 CalcColorIntensity(const EVec3 &color)
{
    return color.x * 0.3f + color.y * 0.59f + color.z * 0.11f;
}

// Wii's name. Takes a light part of the way to gray, and dims it if that makes it darker.
static inline void InterpolateToGray(f32 amount, f32 target, EVec3 &color, f32 &intensity)
{
    f32 keep = 1.0f - amount;
    f32 gray = amount * CalcColorIntensity(color);
    color.x = gray + keep * color.x;
    color.y = gray + keep * color.y;
    color.z = gray + keep * color.z;
    f32 dimmed = amount * target + keep * intensity;
    if (dimmed < intensity)
        intensity = dimmed;
}

void InterpolateToGraySky(f32 amount, Level::LightingEntry &entry)
{
    f32 outside = Globs::pWeatherManager->mMaxOutsideGloomIntensity;
    f32 skylight = Globs::pWeatherManager->mMaxSkylightGloomIntensity;
    g_levelLightingTuning.ProcessOutsideMaxGloomIntensity(outside);
    g_levelLightingTuning.ProcessSkylightMaxGloomIntensity(skylight);
    InterpolateToGray(amount, outside * entry.mOutsideIntensity, *entry.mOutsideColor, entry.mOutsideIntensity);
    InterpolateToGray(amount, outside * entry.mIntensity, *entry.mColor, entry.mIntensity);
    InterpolateToGray(amount, skylight * entry.mSkyLight.mIntensity, *entry.mSkyLight.mColor, entry.mSkyLight.mIntensity);
    InterpolateToGray(amount, skylight * entry.mSkyLight.mOtherIntensity, *entry.mSkyLight.mOtherColor,
                      entry.mSkyLight.mOtherIntensity);
    entry.mShade = amount * 0.18f + (1.0f - amount) * entry.mShade;
}

static inline f32 Clamp(f32 value)
{
    f32 result;
    if (0.0f <= value) {
        result = value;
        result = result <? 1.0f;
    } else {
        result = 0.0f;
    }
    return result;
}

// Wii's name: turns the lights gray in gloom and moves light between them in a lightning flash.
void ApplyWeatherEffects(Level::LightingEntry &entry)
{
    f32 gloom = Globs::pWeatherManager->mGloomLevel;
    if (gloom != 0.0f)
        InterpolateToGraySky(gloom, entry);
    f32 lightning = Globs::pWeatherManager->mLightningLevel;
    if (lightning > 0.0f) {
        {
            EVec3 *c = entry.mColor;
            c->x = Clamp(c->x - lightning);
        }
        {
            EVec3 *c = entry.mColor;
            c->y = Clamp(c->y - lightning);
        }
        {
            EVec3 *c = entry.mColor;
            c->z = Clamp(c->z - lightning);
        }
        entry.mIntensity = Clamp(entry.mIntensity - lightning);
        {
            EVec3 *c = entry.mOutsideColor;
            c->x = Clamp(c->x + lightning);
        }
        {
            EVec3 *c = entry.mOutsideColor;
            c->y = Clamp(c->y + lightning);
        }
        {
            EVec3 *c = entry.mOutsideColor;
            c->z = Clamp(c->z + lightning);
        }
        entry.mOutsideIntensity = Clamp(entry.mOutsideIntensity + lightning);
        entry.mShade = Clamp(entry.mShade + lightning);
        {
            EVec3 *c = entry.mSkyLight.mOtherColor;
            c->x = Clamp(c->x - lightning);
        }
        {
            EVec3 *c = entry.mSkyLight.mOtherColor;
            c->y = Clamp(c->y - lightning);
        }
        {
            EVec3 *c = entry.mSkyLight.mOtherColor;
            c->z = Clamp(c->z - lightning);
        }
        entry.mSkyLight.mOtherIntensity = Clamp(entry.mSkyLight.mOtherIntensity - lightning);
        {
            EVec3 *c = entry.mSkyLight.mColor;
            c->x = Clamp(c->x + lightning);
        }
        {
            EVec3 *c = entry.mSkyLight.mColor;
            c->y = Clamp(c->y + lightning);
        }
        {
            EVec3 *c = entry.mSkyLight.mColor;
            c->z = Clamp(c->z + lightning);
        }
        entry.mSkyLight.mIntensity = Clamp(entry.mSkyLight.mIntensity + lightning);
        EVec2 direction = Globs::pWeatherManager->GetLightningPitchYaw();
        entry.mOutsidePitch = direction.x;
        entry.mOutsideYaw = direction.y;
    }
}

// Wii's name: `amount` of the first and the rest of the second.
void InterpolateSkyLights(f32 amount, const Level::LightingSkyLight &a, const Level::LightingSkyLight &b,
                          Level::LightingSkyLight &out)
{
    f32 rest = 1.0f - amount;
    *out.mColor = amount * *a.mColor + rest * *b.mColor;
    out.mIntensity = amount * a.mIntensity + rest * b.mIntensity;
    *out.mOtherColor = amount * *a.mOtherColor + rest * *b.mOtherColor;
    out.mOtherIntensity = amount * a.mOtherIntensity + rest * b.mOtherIntensity;
}
