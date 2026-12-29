#include "game/simulator/core/cXObject.h"

#include "common/EGlobal.h"

extern f32 _dt;

inline void SpriteSlot::ChangeToSprite(int sprite)
{
    mSpriteID = sprite;
    Globs::pEORGlobals->UpdateSpriteRenderer(this);
}

// Option bits: 1 rises, 2 sinks, 4 pops up to size over the first ten ticks, 8 fades out after
// twenty, 0x20 ends once faded, 0x40 swaps between two sprites.
int SpriteSlot::Tick()
{
    if (mTicksLeft > 0)
        mTicksLeft--;
    if (mTicksLeft == 0) {
        Reset();
        return 0;
    }
    f32 time;
    if (mTicksLeft == -1) {
        time = mTicks;
        mTicks++;
    } else
        time = mTicks - mTicksLeft;
    if (mOptions & 0x40) {
        field_0x24 += (int)(_dt * 1000.0f);
        if (field_0x24 >= field_0x20) {
            int shown = mSpriteID;
            int next = field_0x1c;
            field_0x1c = shown;
            ChangeToSprite(next);
            field_0x24 = 0;
        }
    }
    if (!(mOptions & 4) || time > 10.0f) {
        if (mOptions & 1)
            mAltOffset += 0.01f;
        else if (mOptions & 2)
            mAltOffset -= 0.01f;
    }
    if (mOptions & 4) {
        if (time <= 7.0f)
            field_0x50[0] = field_0x50[1] = mPopSize * time * (1.0f / 7.0f);
        else if (time < 10.0f)
            field_0x50[0] = field_0x50[1] = mPopSize - (mPopSize - 1.0f) * (time - 7.0f) * (1.0f / 3.0f);
        else
            field_0x50[0] = field_0x50[1] = 1.0f;
    }
    if ((mOptions & 8) && time > 20.0f) {
        if (time < 70.0f) {
            field_0x58 = (70.0f - time) * (1.0f / 70.0f);
        } else {
            mPriority = 0;
            field_0x58 = 0.0f;
            if (mOptions & 0x20) {
                mTicksLeft = 0;
                Reset();
                return 0;
            }
        }
    }
    field_0x38++;
    if (field_0x38 == 12) {
        field_0x30 += field_0x34;
        while (field_0x30 < 0)
            field_0x30 += field_0x2c;
        field_0x30 %= field_0x2c;
        field_0x38 = 0;
        return 1;
    }
    return 0;
}
