#include "game/ui/targets/cas/CASArchetypeTarget.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/cas/CasSimDescription.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/core/UIQDTarget.h"
#include "common/EGlobal.h"
#include "game/cas/CasMediator.h"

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
// "CHT_Name..." and "CHT_Desc..." (a prefix of eight) describe the highlighted archetype,
// "CHT_Title" is the grid's title. A leading '0' or '1' on the name is skipped first.
int CASArchetypeTarget::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    text[0] = 0;
    if ((u8)(name[0] - '0') <= 1)
        name++;
    if (strncmp("CHT_Name", name, 8) == 0) {
        ParseNameText((Sim::eArchetype)mArchetype, text);
    } else if (strncmp("CHT_Desc", name, 8) == 0) {
        ParseDescriptionText((Sim::eArchetype)mArchetype, text);
    } else if (UIObjectBase::varcmp("CHT_Title", name)) {
        ewcscpy(text, _globals.GetNewUIString("cas_arch_title", 0));
    } else {
        return 0;
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    return (int)result;
}

void CASArchetypeTarget::ParseDescriptionText(Sim::eArchetype archetype, u16 *text)
{
    switch (archetype) {
    case 0:
        ewcscpy(text, _globals.GetNewUIString("cas_arch_ranger_desc", 0));
        break;
    case 1:
        ewcscpy(text, _globals.GetNewUIString("cas_arch_teacher_desc", 0));
        break;
    case 2:
        ewcscpy(text, _globals.GetNewUIString("cas_arch_mechanic_desc", 0));
        break;
    case 3:
        ewcscpy(text, _globals.GetNewUIString("cas_arch_executive_desc", 0));
        break;
    case 4:
        ewcscpy(text, _globals.GetNewUIString("cas_arch_chef_desc", 0));
        break;
    case 5:
        ewcscpy(text, _globals.GetNewUIString("cas_arch_musician_desc", 0));
        break;
    case 6:
        ewcscpy(text, _globals.GetNewUIString("cas_arch_doctor_desc", 0));
        break;
    default:
        ewcscpy(text, (const u16 *)"");
        break;
    }
}

inline bool CASArchetypeTarget::IsCharacterMale() const
{
    if (mMediator)
        return mMediator->GetEditSimDescription()->GetFlag(0);
    return false;
}

void CASArchetypeTarget::ParseNameText(Sim::eArchetype archetype, u16 *text)
{
    if (IsCharacterMale()) {
        switch (archetype) {
        case 0:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_ranger_m", 0));
            break;
        case 1:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_teacher_m", 0));
            break;
        case 2:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_mechanic_m", 0));
            break;
        case 3:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_executive_m", 0));
            break;
        case 4:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_chef_m", 0));
            break;
        case 5:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_musician_m", 0));
            break;
        case 6:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_doctor_m", 0));
            break;
        default:
            ewcscpy(text, (const u16 *)"");
            break;
        }
    } else {
        switch (archetype) {
        case 0:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_ranger_f", 0));
            break;
        case 1:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_teacher_f", 0));
            break;
        case 2:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_mechanic_f", 0));
            break;
        case 3:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_executive_f", 0));
            break;
        case 4:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_chef_f", 0));
            break;
        case 5:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_musician_f", 0));
            break;
        case 6:
            ewcscpy(text, _globals.GetNewUIString("cas_arch_doctor_f", 0));
            break;
        default:
            ewcscpy(text, (const u16 *)"");
            break;
        }
    }
}
