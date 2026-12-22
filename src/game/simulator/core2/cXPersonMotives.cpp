#include "game/simulator/core2/cXPerson.h"

#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/Motives.h"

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
