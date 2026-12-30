#include "common/EVec3.h"

// 0 to 1 becomes 0 to 255; anything below 0 is 0.
void EVec3::ToU8s(u8 *out) const
{
    const f32 *from = &x;
    for (int i = 2; i >= 0; i--) {
        f32 value = *from++ * 255.0f;
        if (value >= 0.0f)
            *out = (u8)(int)(value <? 255.0f);
        else
            *out = 0;
        out++;
    }
}

// -1 to 1 becomes -127 to 127.
void EVec3::ToS8s(s8 *out) const
{
    const f32 *from = &x;
    int low = -127;
    for (int i = 2; i >= 0; i--) {
        f32 value = *from++ * 127.0f;
        if (value >= -127.0f)
            *out = (s8)(int)(value <? 127.0f);
        else
            *out = low;
        out++;
    }
}

void EVec3::FromS8s(const s8 *in)
{
    f32 *to = &x;
    for (int i = 2; i >= 0; i--)
        *to++ = *in++ * (1.0f / 127.0f);
}
