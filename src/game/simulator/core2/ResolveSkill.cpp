#include "game/animation/SAnimator2.h"
#include "game/simulator/core2/StackElem.h"

class cXObject;

// Wii's names. The clip each kind of animation number stands for; -1 when there is none.
int GetObjectAnimRefPassiveInfluence(cXObject *object, int anim, const AnimRef *&ref);    // 0x1C0A20
int GetPersonStockAnimRef(cXPerson *person, int anim, const AnimRef *&ref);               // 0x1E1498
int GetGlobalAnimRef(cXPerson *person, int anim, const AnimRef *&ref);                    // 0x1E1520
int GetMiscAnimRef(cXPerson *person, int anim, const AnimRef *&ref, bool &mirrored);      // 0x1C0490

// Wii's name. 1 with the clip that an Animate primitive's operands name, or -1.
int resolveSkillForPassiveInfluence(cXObject *object, StackElem *elem, const AnimateNewParam *param,
                                    const AnimRef *&ref, bool &mirrored)
{
    mirrored = false;
    ref = 0;
    int anim = param->mAnim;
    if (param->GetUsesStackVar())
        anim = elem->GetParams()[anim];
    switch ((s8)param->field_0x4) {
    case 0:
        if (GetObjectAnimRefPassiveInfluence(object, anim, ref) == -1)
            return -1;
        break;
    case 2:
        if (GetPersonStockAnimRef(0, anim, ref) == -1)
            return -1;
        break;
    case 1:
        if (GetGlobalAnimRef(0, anim, ref) == -1)
            return -1;
        break;
    case 3:
        if (GetMiscAnimRef(0, anim, ref, mirrored) == -1)
            return -1;
        break;
    }
    return 1;
}
