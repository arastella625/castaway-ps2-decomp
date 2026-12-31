#include "game/SkillMeterParams.h"

extern f32 _gamedt; // 0x49FDC8

// Wii: BlendFloat.
static inline f32 BlendFloat(f32 t, f32 a, f32 b)
{
    return a + t * (b - a);
}

// An angle under or over the full turn starts again at the other end.
static inline f32 WrapAngle(f32 angle)
{
    return angle >= 0.0f ? (angle <= 6.2831855f ? angle : 0.0f) : 6.2831855f;
}

void SkillMeterParams::UpdateBobAndRotation()
{
    fpbobtime += _gamedt;
    if (fpbobtime > 2.0f * fBobDur) {
        int from = pbobS0;
        pbobS0 = pbobS1;
        pbobS1 = from;
        fpbobtime = 0.0f;
    }
    f32 t = fpbobtime * 0.5f / fBobDur;
    fBobHeight = BlendFloat(t, bobrange[pbobS0], bobrange[pbobS1]);
    f32 &angle = fRotateZ;
    angle += _gamedt * 3.0f;
    angle = WrapAngle(angle);
}
