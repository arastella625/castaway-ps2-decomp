#include "game/simulator/core2/cXPerson.h"

#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/Motives.h"

// Wii: sMoodCurvesSetup, and the three sets of mood curves; the sets' names are ours.
extern int sMoodCurvesSetup;                 // 0x49233C
extern MotiveCurveArray<10> sMoodCurvesA;    // 0x5101C8
extern MotiveCurveArray<10> sMoodCurvesB;    // 0x510298
extern MotiveCurveArray<10> sMoodCurvesC;    // 0x510368

static inline void FreeCurves(MotiveCurveSet &set)
{
    for (int i = 0; i < set.size(); i++)
        set[i].SetMaxPoints(0);
}

void cXPerson::CleanupMotiveStatics()
{
    if (sMoodCurvesSetup) {
        FreeCurves(sMoodCurvesA);
        FreeCurves(sMoodCurvesB);
        sMoodCurvesSetup = 0;
        FreeCurves(sMoodCurvesC);
        sMoodCurvesSetup = 0;
    }
}

// A Sim whose definition has its own curves (word 0x33) loads those; the rest take the global
// ones for their species.
void cXPerson::LoadMotiveEffects()
{
    if (mDef[0x33]) {
        mMotiveCurves->LoadFromFile(mSelector->mBehavior->GetNamespaceID(), mDef[0x33]);
    } else {
        s16 id;
        switch (GetSimType()) {
        case 0:
            id = 0x1f5;
            break;
        case 2:
            id = 0x1f7;
            break;
        case 3:
        case 4:
            id = 0x1f9;
            break;
        case 1:
            id = 0x1fb;
            break;
        case 5:
            id = 0x1f7;
            break;
        default:
            return;
        }
        mMotiveCurves->LoadFromFile(mSelector->mBehavior->GetGlobNamespaceID(), id);
    }
}
