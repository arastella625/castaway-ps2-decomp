#include "game/ui/targets/tsc5/SWSTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/AptViewer.h"
#include "base/core/ewcs.h"
#include "game/ui/core/UIQDTarget.h"
#include "common/StringFunctions.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"

// Wii also drops the cursor's visibility reference and destroys its WiiMote interactor here.
SWSTarget::~SWSTarget()
{
    PopControllerButtonFilter();
    CleanupSimSwitcherAllocations();
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4c);
    UIObjectBaseClean();
}

void SWSTarget::ActivateSimSwitcher()
{
    if (!_globals.field_0x4c4)
        mWantActive = true;
}

void SWSTarget::DeactivateSimSwitcher()
{
    mWantActive = false;
}

// The Sim to switch to, as long as it can still be reached from the selected one within six
// steps; otherwise the selected Sim takes its place.
cXPerson *SWSTarget::GetSimSwitcherPlayer()
{
    if (mActive && mSelectedPerson) {
        if (_globals.mPlayerPerson == 0)
            return 0;
        if (GetObjectModule() == 0 || !GetObjectModule()->IsSelectionSwitchingAllowed())
            return 0;
        bool found = false;
        int tries = 6;
        cXPerson *person = _globals.mPlayerPerson;
        do {
            person = _globals.FindNextSelectablePerson(person, true);
            tries--;
            if (person == mSelectedPerson)
                found = true;
        } while (!found && tries && person != _globals.mPlayerPerson);
        if (!found)
            mSelectedPerson = _globals.mPlayerPerson;
        return mSelectedPerson;
    }
    return 0;
}

bool SWSTarget::IsSimSwitcherActive()
{
    return mActive || mWantActive;
}

SWSTarget::SWSRecord::SWSRecord(cXPerson *person, const Interaction *interaction, const BString2 &text,
                                u32 icon, ERShader *shader, bool a)
{
    mPerson = person;
    field_0x20 = a;
    mInteraction = interaction;
    if (interaction && !a)
        mInteractionID = interaction->GetID();
    else
        mInteractionID = 0;
    mText = text;
    field_0x10 = icon;
    mShader = (EResource *)shader;
    field_0x1c = false;
    if (mShader)
        mShader->AddRef();
}

void SWSTarget::PushControllerButtonFilter()
{
    if (mButtonFilter == 0) {
        mButtonFilter = _globals.mAptViewer->PushAptButtonFilter(mBankName);
        _globals.mAptViewer->AddCmdToAptButtonFilter(mButtonFilter, (ECTRL_CMD)1);
        _globals.mAptViewer->AddCmdToAptButtonFilter(mButtonFilter, (ECTRL_CMD)2);
        _globals.mAptViewer->AddCmdToAptButtonFilter(mButtonFilter, (ECTRL_CMD)3);
        _globals.mAptViewer->AddCmdToAptButtonFilter(mButtonFilter, (ECTRL_CMD)4);
        _globals.mAptViewer->AddCmdToAptButtonFilter(mButtonFilter, (ECTRL_CMD)5);
        _globals.mAptViewer->AddCmdToAptButtonFilter(mButtonFilter, (ECTRL_CMD)9);
        _globals.mScreenManager->SetHandlesInput((UIScreenID)0x4c, true);
    }
}

void SWSTarget::PopControllerButtonFilter()
{
    if (mButtonFilter) {
        _globals.mAptViewer->PopAptButtonFilter(mButtonFilter);
        mButtonFilter = 0;
        _globals.mScreenManager->SetHandlesInput((UIScreenID)0x4c, false);
    }
}

void SWSTarget::CleanupSimSwitcherAllocations()
{
    for (int row = 0; row < 6; row++) {
        for (int i = 0; i < 9; i++) {
            SWSRecord *record = mRecords[row][i];
            if (record) {
                delete record;
                mRecords[row][i] = 0;
            }
        }
    }
}

Interaction *SWSTarget::GetInteractionFromID(cXPerson *person, int id) const
{
    int count = person->mActionQueue.Count();
    for (int i = 0; i < count; i++) {
        Interaction *interaction = person->GetIndAction(i, true);
        if (interaction->GetID() == id)
            return interaction;
    }
    return 0;
}

// The row's first entry is the Sim; "SWS_aqn_<n>" is entry n + 1 of the row.
int SWSTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (UIObjectBase::varcmp("SWS_title", name)) {
        SWSRecord *record = mRecords[mRow][0];
        if (record)
            ewcscpy(text, record->mText.c_str());
    } else if (UIObjectBase::varcmp("SWS_action", name)) {
        SWSRecord *record = mRecords[mRow][mColumn];
        if (record)
            ewcscat(text, record->mText.c_str());
    } else if (!strncmp("SWS_aqn_", name, 8)) {
        SWSRecord *record = mRecords[mRow][AtoI(name + 8) + 1];
        if (record)
            ewcscpy(text, record->mText.c_str());
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}
