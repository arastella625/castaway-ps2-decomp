#include "game/ui/targets/cas/CASArchetypeTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/cas/CasSimDescription.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/cas/CasMediator.h"

// "CHT_InitCell" asks which archetype cell to highlight: the edited Sim's. Without a Sim the
// empty buffer goes back at once, as on the Wii.
int CASArchetypeTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (strcmp("CHT_InitCell", name) == 0) {
        CasSimDescription *sim = mMediator->GetEditSimDescription();
        if (!sim)
            return (int)result;
        mArchetype = sim->GetArchetype();
        Snprintf(result, 0x20, "%d", mArchetype);
    }
    result[0x1f] = 0;
    strlen(result);
    return (int)result;
}

// Flash reports the highlighted cell; the Wii's grid and rumble variables are not on PS2.
void CASArchetypeTarget::SetVariable(const char *name, const char *value)
{
    if (strcmp("CHT_CurrCell", name) == 0) {
        Sscanf(value, "%d", &mArchetype);
        UIAUDIO::Instance()->PlaySound(0xD2EA5CE5);
    }
}

// Empty on PS2: the Wii tracks the pointer over the grid here.
void CASArchetypeTarget::Update()
{
}