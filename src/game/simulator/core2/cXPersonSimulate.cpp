#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"

// One tick: the motives every 60, then the steady changes the trees have set up (each stops at its
// own limit), and the Sim's skills kept at 1,000 or less.
int cXPerson::Simulate(int time)
{
    int result = cXObject::Simulate(time);
    if (field_0x598 && mAnimator->Slot10() == 1)
        field_0x598 = 0;
    if (result) {
        if (time >= field_0x214 + 60) {
            field_0x214 = time;
            SimMotives();
        }
        if ((GetPersonData(8) + 1) & 0x8000)
            SetPersonData(8, 0);
        else
            SetPersonData(8, GetPersonData(8) + 1);
        for (MotiveInc *inc = mMotiveIncs.begin(); inc != mMotiveIncs.end(); ++inc) {
            f32 *motive = &mMotives.mMotives[inc->mMotive];
            f32 delta = inc->mDelta;
            f32 limit = inc->mLimit;
            if (delta < 0.0f) {
                if (*motive > limit) {
                    *motive += delta;
                    if (*motive < limit)
                        *motive = limit;
                }
            } else if (delta > 0.0f) {
                if (*motive < limit) {
                    *motive += delta;
                    if (*motive > limit)
                        *motive = limit;
                }
            }
        }
        for (u32 i = 8; i <= 0x11; i++) {
            if (GetNeighbor()->GetNeighborPersonData(i) > 1000)
                GetNeighbor()->SetNeighborPersonData(i, 1000);
        }
        if (GetPersonData(1)) {
            RunTree("display money balloon");
            SetPersonData(1, 0);
        }
    }
    return result;
}
