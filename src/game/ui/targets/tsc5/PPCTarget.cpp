#include "game/ui/targets/tsc5/PPCTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/statemachine/UIObjectBase.h"

// The game's copy is TutorialGUIManager's (0x4CFCB8); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

int PPCTarget::SimoleonsToConvert()
{
    return mPetPoints * UISimulatorSupport::GetSimoleonsPerPetPoint();
}

// The movie's layout numbers: the panel type and the box sizes.
char *PPCTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (strcmp("PPC_exists", name) == 0)
        strcpy(value, sLoaded);
    else if (UIObjectBase::varcmp("PPC_swf_Type", name))
        Sprintf(value, "%i", 2);
    else if (UIObjectBase::varcmp("PPC_swf_boxWidth", name))
        Sprintf(value, "%i", 0x1c0);
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight1", name))
        Sprintf(value, "%i", 0x180);
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight2", name))
        Sprintf(value, "%i", 0x28);
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight3", name))
        Sprintf(value, "%i", 0x80);
    strlen(value);
    return value;
}
