#include "game/cas/Zodiac.h"

#include "common/EGlobal.h"
#include "game/cas/CasUtils.h"

extern bool sInited;
extern ELocString sLocalized[12];

// Where each of the five values a sign is judged by sits in a Sim's personality data. The
// name is ours.
extern const int kZodiacPersonalityIndices[PERSONALITY_COUNT];

bool InitZodiac()
{
    if (!sInited) {
        sLocalized[0] = _globals.GetPDAString("zodiac_aries");
        sLocalized[1] = _globals.GetPDAString("zodiac_taurus");
        sLocalized[2] = _globals.GetPDAString("zodiac_gemini");
        sLocalized[3] = _globals.GetPDAString("zodiac_cancer");
        sLocalized[4] = _globals.GetPDAString("zodiac_leo");
        sLocalized[5] = _globals.GetPDAString("zodiac_virgo");
        sLocalized[6] = _globals.GetPDAString("zodiac_libra");
        sLocalized[7] = _globals.GetPDAString("zodiac_scorpio");
        sLocalized[8] = _globals.GetPDAString("zodiac_sagittarius");
        sLocalized[9] = _globals.GetPDAString("zodiac_capricorn");
        sLocalized[10] = _globals.GetPDAString("zodiac_aquarius");
        sLocalized[11] = _globals.GetPDAString("zodiac_pisces");
        sInited = true;
    }
    return sInited;
}

// The sign whose five typical values are nearest the Sim's, by squared distance. PS2 inlines
// it, and passes floats where the Wii's takes chars.
static inline s16 ComputeZodiacSignAux(const f32 *values)
{
    int best = -1;
    f32 bestDistance = 7736.0f;
    for (int sign = 1; sign < 13; sign++) {
        f32 distance = 0.0f;
        for (int i = 0; i < PERSONALITY_COUNT; i++) {
            f32 difference = values[i] - (s8)zodiacPersonalityValues[sign - 1][i];
            distance += difference * difference;
        }
        if (distance < bestDistance) {
            bestDistance = distance;
            best = sign;
        }
    }
    if (best < 1 || best > 12)
        best = 1;
    return best;
}

// A Sim's personality values are stored times 100.
s16 ComputeZodiacSign(const s16 *personality)
{
    f32 values[PERSONALITY_COUNT];
    for (int i = 0; i < PERSONALITY_COUNT; i++)
        values[i] = personality[kZodiacPersonalityIndices[i]] * 0.01f;
    return ComputeZodiacSignAux(values);
}

const u16 *GetZodiacName(s16 sign)
{
    if (!sInited)
        InitZodiac();
    if (sign < 1)
        sign = 1;
    else if (sign > 12)
        sign = 12;
    return sLocalized[sign - 1];
}

s16 ComputeZodiacSignFromSimDesc(const u8 *personality)
{
    f32 values[PERSONALITY_COUNT];
    values[0] = personality[0];
    values[1] = personality[1];
    values[2] = personality[2];
    values[3] = personality[3];
    values[4] = personality[4];
    return ComputeZodiacSignAux(values);
}
