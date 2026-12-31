#ifndef GAME_SKILLMETERPARAMS_H
#define GAME_SKILLMETERPARAMS_H

#include "common/EVec3.h"

// Wii: SkillMeterParams, how the meter over a Sim looks and moves. The Wii's names.
class SkillMeterParams {
public:
    static f32 fBobDur;             // 0x49AA90  half the seconds from one height to the other
    static f32 OuterColorScaler;    // 0x49AA94
    static f32 fBobHeight;          // 0x49AA98
    static f32 fRotateZ;            // 0x49AA9C
    static f32 fTranslateZ;         // 0x49AAA0  above the head
    static f32 bobrange[2];         // 0x49AAA8  the two heights
    static f32 fpbobtime;           // 0x49AAB0
    static int pbobS0;              // 0x49AAB4  the height it comes from
    static int pbobS1;              // 0x49AAB8  the one it goes to
    static EVec3 vSkillMeterColor;  // 0x514B20
    static EVec3 vRepairMeterColor; // 0x514B30

    static void UpdateBobAndRotation(); // 0x322430
};

#endif
