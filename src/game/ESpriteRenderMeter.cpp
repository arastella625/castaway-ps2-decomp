#include "game/ESpriteRenderInline.h"

// Wii's names.
class SkillMeterParams {
public:
    static EVec3 vSkillMeterColor;  // 0x514B20
    static EVec3 vRepairMeterColor; // 0x514B30
    static f32 OuterColorScaler;    // 0x49AA94
};

const f32 kMeterTime = 0.3f;
const f32 kPopTime = kMeterTime * 0.7f;

// The meter shrinks away in 0.3 seconds and pops in: up to one and a half times its size in 0.21
// seconds, then back to its size by 0.3.
f32 ESpriteRender::UpdateSkillMeter(EVec3 &color, EVec3 &outerColor)
{
    f32 size = 1.0f;
    f32 time;
    switch (mSkillMeterState) {
    case 3:
    case 4:
        if (mSkillMeterTime < kMeterTime) {
            size = 1.0f - mSkillMeterTime * (1.0f / kMeterTime);
        } else {
            RELEASE_REF(mMeterModel);
            ((ESim *)mObject->mESimPerson)->mSkillMeterRenderer = this;
            mMeterModel = (ERModel *)_modelman.AddRef(kSkillMeterModel, 0, 0);
            mSkillMeterState = mSkillMeterState == 3 ? 8 : 9;
            mSkillMeterTime = 0.0f;
        }
        break;
    case 7:
        time = mSkillMeterTime;
        if (time < kPopTime) {
            size = time * (1.5f / kPopTime);
        } else if (time < kMeterTime) {
            time -= kPopTime;
            size = time * (1.0f / (kMeterTime - kPopTime));
            size = (1.0f - size) * 0.5f + 1.0f;
        } else
            mSkillMeterState = 0;
        break;
    case 5:
    case 6:
        if (mSkillMeterTime < kMeterTime) {
            size = 1.0f - mSkillMeterTime * (1.0f / kMeterTime);
        } else {
            RELEASE_REF(mMeterModel);
            ((ESim *)mObject->mESimPerson)->mSkillMeterRenderer = 0;
            mSkillMeterState = 7;
            mSkillMeterTime = 0.0f;
            size = mSkillMeterTime;
        }
        break;
    case 8:
    case 9:
        time = mSkillMeterTime;
        if (time < kPopTime) {
            size = time * (1.5f / kPopTime);
        } else if (time < kMeterTime) {
            time -= kPopTime;
            size = time * (1.0f / (kMeterTime - kPopTime));
            size = (1.0f - size) * 0.5f + 1.0f;
        } else
            mSkillMeterState = mSkillMeterState == 8 ? 1 : 2;
        break;
    }
    if (mSkillMeterState == 1 || mSkillMeterState == 5 || mSkillMeterState == 8)
        color = SkillMeterParams::vSkillMeterColor;
    else
        color = SkillMeterParams::vRepairMeterColor;
    outerColor = color * SkillMeterParams::OuterColorScaler;
    return size;
}
