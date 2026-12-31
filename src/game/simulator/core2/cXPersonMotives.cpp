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

// Wii: a second file-local sMotiveCurveMap, the motive of each curve of a set. Motives.cpp has the
// other, so the name here is ours.
extern const int sMoodCurveMap[]; // 0x4B8858

#ifdef NON_MATCHING
// 77 of 103 words line up (21 differ): in all three loops the counter and the byte offset take
// $s0 and $s1 the other way round. Tried: a counter for each loop, the loop as an inline taking the
// set by pointer and by reference, a pointer that walks the map, the curve as a reference, the
// motive as a local, do/while around the body, its first call and its second, a while loop, unsigned and
// s16 counters, and the element through begin(), a pointer sum and a byte offset.
void cXPerson::InitializeMotiveStatics()
{
    if (!sMoodCurvesSetup) {
        MotiveCurveSet *set = &sMoodCurvesA;
        int i;
        for (i = 0; i < set->size(); i++) {
            (*set)[i].SetMotive(sMoodCurveMap[i]);
            (*set)[i].SetMaxPoints(5);
        }
        set->LoadFromFile(sGlobNamespaceID, 0x1f6);
        set = &sMoodCurvesB;
        for (i = 0; i < set->size(); i++) {
            (*set)[i].SetMotive(sMoodCurveMap[i]);
            (*set)[i].SetMaxPoints(5);
        }
        set->LoadFromFile(sGlobNamespaceID, 0x1fc);
        set = &sMoodCurvesC;
        for (i = 0; i < set->size(); i++) {
            (*set)[i].SetMotive(sMoodCurveMap[i]);
            (*set)[i].SetMaxPoints(5);
        }
        set->LoadFromFile(sGlobNamespaceID, 0x1f8);
        sMoodCurvesSetup = 1;
    }
}
#endif

// Wii's names.
extern int gInteractionRandCount; // 0x49231C

int cXPerson::CalcInteractionRandCount()
{
    if (sUseScalingInteractionRange) {
        f32 lowest = 100.0f;
        for (int i = 0; i < 10; i++) {
            int motive = sMoodCurveMap[i];
            if (motive == 13)
                continue;
            if (motive == 10 && GetSimType() != 2)
                continue;
            if (motive == 12 && !IsDog())
                continue;
            if (mMotives.mMotives[motive] < lowest)
                lowest = mMotives.mMotives[motive];
        }
        lowest += 100.0f;
        lowest = lowest * 0.005f * gInteractionRandCount;
        lowest += 0.75f;
        int count = (int)lowest;
        return count > 0 ? count : 1;
    }
    return gInteractionRandCount;
}

// Wii's name. The mood: the mean of the motives, each weighed by its curve's value.
// BUG: types 2, 3 and 4 (the animals) have no curves, and go on with a null set.
void cXPerson::CalcHappy()
{
    MotiveCurveSet *curves = 0;
    f32 total = 0.0f;
    f32 weights = 0.0f;
    switch (GetSimType()) {
    case 0:
        curves = &sMoodCurvesA;
        break;
    case 1:
        curves = &sMoodCurvesB;
        break;
    case 5:
        curves = &sMoodCurvesC;
        break;
    case 2:
    case 3:
    case 4:
        break;
    default:
        return;
    }
    for (MotiveCurve *i = curves->begin(); i != curves->end(); ++i) {
        f32 motive = mMotives.mMotives[i->mMotive];
        f32 value = i->GetValue(motive);
        weights += value;
        total += motive * value;
    }
    mMotives.mMotives[3] = total / weights;
}
