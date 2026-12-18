#include "game/ui/targets/cas/CASPersonalTarget.h"
#include "common/StringFunctions.h"
#include "common/EGlobal.h"
#include "game/cas/CasMediator.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/Zodiac.h"
#include "game/statemachine/UIObjectBase.h"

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
