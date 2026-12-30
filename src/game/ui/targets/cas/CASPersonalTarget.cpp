#include "game/ui/targets/cas/CASPersonalTarget.h"
#include "common/StringFunctions.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/cas/CasMediator.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/Zodiac.h"
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/core/UIQDTarget.h"
#include "base/core/ewcs.h"

// ~CasListener's body is in its own file; this destructor contains it.
inline CasListener::~CasListener()
{
}

CASPersonalTarget::~CASPersonalTarget()
{
    mMediator->RemoveListener(this);
    UIScreenManager *manager = _globals.mScreenManager;
    if (field_0x98)
        manager->UnloadUIScreen((UIScreenID)0x15);
    else
        manager->UnloadUIScreen((UIScreenID)0x13);
    UIObjectBaseClean();
}

// Nothing each frame: the screen reacts only to Flash's variables.
void CASPersonalTarget::Update()
{
}

void CASPersonalTarget::SetVariable(const char *name, const char *value)
{
    s8 number = AtoI(value);
    if (varcmp("CAS_cpr_neatVal", name)) {
        mSavedPersVals[3] = number;
    } else if (varcmp("CAS_cpr_outgoingVal", name)) {
        mSavedPersVals[0] = number;
    } else if (varcmp("CAS_cpr_activeVal", name)) {
        mSavedPersVals[4] = number;
    } else if (varcmp("CAS_cpr_playfulVal", name)) {
        mSavedPersVals[2] = number;
    } else if (varcmp("CAS_cpr_niceVal", name)) {
        mSavedPersVals[1] = number;
    } else if (varcmp("CAS_cpr_animate", name)) {
        HandlePersonalityAnimation(value);
    } else if (varcmp("CAS_cpr_exportDone", name)) {
        int zodiac = ComputeZodiacSignFromSimDesc((const u8 *)mSavedPersVals);
        char sign[3];
        Snprintf(sign, sizeof(sign), "%d", zodiac);
        sign[2] = 0;
        const char *const args[] = { sign };
        AptViewer_CallFunction("cprSetSign", 0, 0, 1, args);
    } else if (varcmp("CAS_cap_aspVal", name)) {
    } else if (varcmp("CAS_subnav", name)) {
        if (!field_0x98) {
            char row[3];
            char column[3];
            strncpy(row, value, 2);
            strncpy(column, value + 2, 2);
            row[2] = 0;
            column[2] = 0;
            SetVariableSubnav((UIScreenID)0x13, AtoI(row), AtoI(column));
        }
    }
}

// The edited Sim's five trait values for Flash, as text; the export asks Flash to show the
// star sign those values give. A char * from Apt's heap, as int.
int CASPersonalTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    CasSimDescription *description = mMediator->GetEditSimDescription();
    if (!description)
        return (int)result;
    if (varcmp("CAS_cpr_neatVal", name)) {
        Snprintf(result, 0x20, "%d", description->GetPersonalityValue((PersonalityEnum)3));
    } else if (varcmp("CAS_cpr_outgoingVal", name)) {
        Snprintf(result, 0x20, "%d", description->GetPersonalityValue((PersonalityEnum)0));
    } else if (varcmp("CAS_cpr_activeVal", name)) {
        Snprintf(result, 0x20, "%d", description->GetPersonalityValue((PersonalityEnum)4));
    } else if (varcmp("CAS_cpr_playfulVal", name)) {
        Snprintf(result, 0x20, "%d", description->GetPersonalityValue((PersonalityEnum)2));
    } else if (varcmp("CAS_cpr_niceVal", name)) {
        Snprintf(result, 0x20, "%d", description->GetPersonalityValue((PersonalityEnum)1));
    } else if (varcmp("CAS_cpr_exportDone", name)) {
        int zodiac = ComputeZodiacSignFromSimDesc(description->GetPersonalityArray());
        char sign[3];
        Snprintf(sign, sizeof(sign), "%d", zodiac);
        sign[2] = 0;
        const char *const args[] = { sign };
        AptViewer_CallFunction("cprSetSign", 0, 0, 1, args);
    } else if (varcmp("CAS_cap_aspVal", name)) {
        Snprintf(result, 0x20, "0");
    }
    result[0x1f] = 0;
    strlen(result);
    return (int)result;
}

// "CAS_cpr_signName<n>" names a star sign, "CAS_cpr_text<Trait>" describes a trait,
// "CAS_cap_description<n>" (empty here) an aspiration; the title depends on which screen this
// is. A leading '0' or '1' on the name is skipped first.
int CASPersonalTarget::GetLocalizable(const char *name)
{
    u16 text[0x1000];
    text[0] = 0;
    if ((u8)(name[0] - '0') <= 1)
        name++;
    if (strncmp("CAS_cpr_signName", name, 0x10) == 0) {
        ParseSignText(AtoI(name + 0x10), text);
    } else if (strncmp("CAS_cpr_text", name, 0xc) == 0) {
        ParsePersonalityText(name, text);
    } else if (strncmp("CAS_cap_description", name, 0x13) == 0) {
        ParseDescriptionText(AtoI(name + 0x13), text);
    } else if (varcmp("CAS_cap_highScore", name)) {
        ewcscpy(text, _globals.GetNewUIString("cas_asp_high", 0));
    } else if (varcmp("CAS_ScreenTitle", name)) {
        if (field_0x98)
            ewcscpy(text, _globals.GetNewUIString("cas_title_personality", 0));
        else
            ewcscpy(text, _globals.GetNewUIString("cas_title_aspirations", 0));
    } else if (varcmp("CAS_SubselectName", name)) {
        GetLocalizableSubnav((UIScreenID)0x13, AtoI(name + 0x11), text);
    } else if (varcmp("CAS_done", name)) {
        ewcscpy(text, _globals.GetNewUIString("cas_done", 0));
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

// Signs 0 to 11, Aries to Pisces, from the PDA strings.
void CASPersonalTarget::ParseSignText(s16 sign, u16 *text)
{
    switch (sign) {
    case 0:
        ewcscpy(text, _globals.GetPDAString("zodiac_aries"));
        break;
    case 1:
        ewcscpy(text, _globals.GetPDAString("zodiac_taurus"));
        break;
    case 2:
        ewcscpy(text, _globals.GetPDAString("zodiac_gemini"));
        break;
    case 3:
        ewcscpy(text, _globals.GetPDAString("zodiac_cancer"));
        break;
    case 4:
        ewcscpy(text, _globals.GetPDAString("zodiac_leo"));
        break;
    case 5:
        ewcscpy(text, _globals.GetPDAString("zodiac_virgo"));
        break;
    case 6:
        ewcscpy(text, _globals.GetPDAString("zodiac_libra"));
        break;
    case 7:
        ewcscpy(text, _globals.GetPDAString("zodiac_scorpio"));
        break;
    case 8:
        ewcscpy(text, _globals.GetPDAString("zodiac_sagittarius"));
        break;
    case 9:
        ewcscpy(text, _globals.GetPDAString("zodiac_capricorn"));
        break;
    case 10:
        ewcscpy(text, _globals.GetPDAString("zodiac_aquarius"));
        break;
    case 11:
        ewcscpy(text, _globals.GetPDAString("zodiac_pisces"));
        break;
    default:
        ewcscpy(text, (const u16 *)"");
        break;
    }
}

void CASPersonalTarget::ParsePersonalityText(const char *name, u16 *text)
{
    if (varcmp("CAS_cpr_textSloppy", name)) {
        ewcscpy(text, _globals.GetPDAString("personality_1sloppy"));
    } else if (varcmp("CAS_cpr_textNeat", name)) {
        ewcscpy(text, _globals.GetPDAString("personality_1neat"));
    } else if (varcmp("CAS_cpr_textShy", name)) {
        ewcscpy(text, _globals.GetPDAString("personality_2shy"));
    } else if (varcmp("CAS_cpr_textOutgoing", name)) {
        ewcscpy(text, _globals.GetPDAString("personality_2outgoing"));
    } else if (varcmp("CAS_cpr_textLazy", name)) {
        ewcscpy(text, _globals.GetPDAString("personality_3lazy"));
    } else if (varcmp("CAS_cpr_textActive", name)) {
        ewcscpy(text, _globals.GetPDAString("personality_3active"));
    } else if (varcmp("CAS_cpr_textSerious", name)) {
        ewcscpy(text, _globals.GetPDAString("personality_4serious"));
    } else if (varcmp("CAS_cpr_textPlayful", name)) {
        ewcscpy(text, _globals.GetPDAString("personality_4playful"));
    } else if (varcmp("CAS_cpr_textGrouchy", name)) {
        ewcscpy(text, _globals.GetPDAString("personality_5grouchy"));
    } else if (varcmp("CAS_cpr_textNice", name)) {
        ewcscpy(text, _globals.GetPDAString("personality_5nice"));
    }
}

void CASPersonalTarget::ParseDescriptionText(s16 index, u16 *text)
{
    ewcscpy(text, (const u16 *)"");
}

void CASPersonalTarget::GetLocalizableSubnav(UIScreenID screen, int row, u16 *text)
{
}

s16 CASPersonalTarget::ConvertFromPersonalityTextToEnum(const char *text)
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

void CASPersonalTarget::HandlePersonalityAnimation(const char *text)
{
    CasSimRenderer *renderer = mMediator->mSimRenderer;
    if (renderer)
        renderer->PlayPersonalityAnim(ConvertFromPersonalityTextToEnum(text));
}

// Empty on PS2.
void CASPersonalTarget::SetVariableSubnav(UIScreenID screen, int row, int column)
{
}

CASPersonalTarget::CASPersonalTarget(CasMediator &mediator, bool a) : field_0x98(a)
{
    UI_OBJECT_FUNCTORS(CASPersonalTarget);
    mBankName = "CASPersonalTarget";
    UIObjectBaseInit();
    InstallSetVariableCommand("CAS_subnav");
    InstallGetLocalizableCommand("CAS_ScreenTitle");
    InstallGetLocalizableCommand("CAS_SubselectName");
    InstallGetLocalizableCommand("CAS_done");
    InstallGetVariableCommand("CAS_cpr_neatVal");
    InstallGetVariableCommand("CAS_cpr_outgoingVal");
    InstallGetVariableCommand("CAS_cpr_activeVal");
    InstallGetVariableCommand("CAS_cpr_playfulVal");
    InstallGetVariableCommand("CAS_cpr_niceVal");
    InstallGetVariableCommand("CAS_cap_aspVal");
    InstallGetVariableCommand("CAS_cpr_exportDone");
    InstallSetVariableCommand("CAS_cpr_neatVal");
    InstallSetVariableCommand("CAS_cpr_outgoingVal");
    InstallSetVariableCommand("CAS_cpr_activeVal");
    InstallSetVariableCommand("CAS_cpr_playfulVal");
    InstallSetVariableCommand("CAS_cpr_niceVal");
    InstallSetVariableCommand("CAS_cpr_exportDone");
    InstallSetVariableCommand("CAS_cpr_animate");
    InstallSetVariableCommand("CAS_cap_aspVal");
    InstallGetLocalizableCommand("CAS_cpr_signName0");
    InstallGetLocalizableCommand("CAS_cpr_signName1");
    InstallGetLocalizableCommand("CAS_cpr_signName2");
    InstallGetLocalizableCommand("CAS_cpr_signName3");
    InstallGetLocalizableCommand("CAS_cpr_signName4");
    InstallGetLocalizableCommand("CAS_cpr_signName5");
    InstallGetLocalizableCommand("CAS_cpr_signName6");
    InstallGetLocalizableCommand("CAS_cpr_signName7");
    InstallGetLocalizableCommand("CAS_cpr_signName8");
    InstallGetLocalizableCommand("CAS_cpr_signName9");
    InstallGetLocalizableCommand("CAS_cpr_signName10");
    InstallGetLocalizableCommand("CAS_cpr_signName11");
    InstallGetLocalizableCommand("CAS_cpr_textSloppy");
    InstallGetLocalizableCommand("CAS_cpr_textNeat");
    InstallGetLocalizableCommand("CAS_cpr_textShy");
    InstallGetLocalizableCommand("CAS_cpr_textOutgoing");
    InstallGetLocalizableCommand("CAS_cpr_textLazy");
    InstallGetLocalizableCommand("CAS_cpr_textActive");
    InstallGetLocalizableCommand("CAS_cpr_textSerious");
    InstallGetLocalizableCommand("CAS_cpr_textPlayful");
    InstallGetLocalizableCommand("CAS_cpr_textGrouchy");
    InstallGetLocalizableCommand("CAS_cpr_textNice");
    InstallGetLocalizableCommand("CAS_cap_highScore");
    InstallGetLocalizableCommand("CAS_cap_description0");
    InstallGetLocalizableCommand("CAS_cap_description1");
    InstallGetLocalizableCommand("CAS_cap_description2");
    InstallGetLocalizableCommand("CAS_cap_description3");
    InstallGetLocalizableCommand("CAS_cap_description4");
    Install2DObject("CAS_cap_itemShader0", 0x9F93FF74, 0);
    Install2DObject("CAS_cap_itemShader1", 0x9F93FF74, 0);
    Install2DObject("CAS_cap_itemShader2", 0x9F93FF74, 0);
    Install2DObject("CAS_cap_itemShader3", 0x9F93FF74, 0);
    Install2DObject("CAS_cap_itemShader4", 0x9F93FF74, 0);
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    memset(mSavedPersVals, 0, sizeof(mSavedPersVals));
    UIScreenManager *manager = _globals.mScreenManager;
    if (field_0x98) {
        Install2DObject("PER_titleIcon", 0x6CCC0246, 0);
        manager->LoadUIScreen((UIScreenID)0x15);
    } else {
        Install2DObject("ASP_titleIcon", 0xA4EC73D5, 0);
        manager->LoadUIScreen((UIScreenID)0x13);
    }
    mediator.AddListener(this);
}
