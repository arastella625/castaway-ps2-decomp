#include "game/ui/targets/cas/CASPersonalTarget.h"
#include "common/StringFunctions.h"
#include "game/statemachine/UIObjectBase.h"

int CASPersonalTarget::ConvertFromPersonalityTextToEnum(const char *text)
{
    if (UIObjectBase::varcmp("Sloppy", text))
        return 0;
    if (UIObjectBase::varcmp("Neat", text))
        return 1;
    if (UIObjectBase::varcmp("Shy", text))
        return 2;
    if (UIObjectBase::varcmp("Outgoing", text))
        return 3;
    if (UIObjectBase::varcmp("Lazy", text))
        return 4;
    if (UIObjectBase::varcmp("Active", text))
        return 5;
    if (UIObjectBase::varcmp("Serious", text))
        return 6;
    if (UIObjectBase::varcmp("Playful", text))
        return 7;
    if (UIObjectBase::varcmp("Grouchy", text))
        return 8;
    if (UIObjectBase::varcmp("Nice", text))
        return 9;
    return 5;
}

s8 CASPersonalTarget::GetSavedPersVal(s8 trait)
{
    return mSavedPersVals[trait];
}
