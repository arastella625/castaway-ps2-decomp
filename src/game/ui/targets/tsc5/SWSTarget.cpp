#include "game/ui/targets/tsc5/SWSTarget.h"
#include "common/EGlobal.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/AptViewer.h"
#include "base/core/ewcs.h"
#include "game/ui/core/UIQDTarget.h"
#include "common/StringFunctions.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/GameData.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/ActionMenuInline.h"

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

// SWS_highlight is two digits, the row and the entry in it.
void SWSTarget::SetVariable(const char *name, const char *value)
{
    if (varcmp("SWS_highlight", name)) {
        int oldRow = mRow;
        char row[16];
        char column[16];
        strncpy(row, value, 1);
        row[1] = 0;
        strncpy(column, value + 1, 1);
        column[1] = 0;
        mRow = AtoI(row);
        mColumn = AtoI(column);
        if (mRow > mNumSims - 1)
            mRow = mNumSims - 1;
        if (mColumn > mCounts[mRow] - 1)
            mColumn = mCounts[mRow] - 1;
        if (oldRow != mRow) {
            SWSRecord *record = mRecords[mRow][0];
            if (record && record->mPerson && record->mPerson->IsInWorldOutOfLine() &&
                record->mPerson->IsSelectableByPlayer() && record->mPerson->GetData(0x22) == 0 &&
                !record->mPerson->IsAtWork()) {
                mSelectedPerson = record->mPerson;
                UIAUDIO::Instance()->PlaySound(0x374bdcea);
            }
        }
    } else if (varcmp("SWS_delete_action", name)) {
        if (mColumn != 0 && mColumn <= mCounts[mRow] - 1) {
            SWSRecord *record = mRecords[mRow][mColumn];
            if (record && !record->field_0x1c && !record->field_0x20) {
                cXPerson *person = record->mPerson;
                if (person) {
                    if (!person->IsAtWork()) {
                        record->mInteraction =
                            GetInteractionFromID(record->mPerson, record->mInteractionID);
                        if (record->mInteraction && !record->mInteraction->GetCancelled()) {
                            person->RemoveAction(record->mInteractionID);
                            UIAUDIO::Instance()->PlaySound(0x374bdcea);
                            record->field_0x1c = true;
                        }
                    } else {
                        person->IsAtWork();
                    }
                }
            }
        }
    } else if (varcmp("SWS_show_callback", name)) {
        mBusy = false;
    } else if (varcmp("SWS_hide_callback", name)) {
        mBusy = false;
        CleanupSimSwitcherAllocations();
        H2DTarget::ReleasePause(false);
        mActive = false;
    } else if (varcmp("SWS_loaded", name)) {
        mLoaded = true;
    }
}

// The values GetVariable copies; as arrays, not literals, strcpy stays a call.
static const char sLoaded[] = "loaded";
static const char sZero[] = "0";
static const char sOne[] = "1";

int SWSTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("SWS_sim_count", name)) {
        Sprintf(result, "%d", mNumSims);
    } else if (varcmp("SWS_highlight_start", name)) {
        Sprintf(result, "%d", mHighlightStart);
    } else if (strncmp("SWS_act_count_", name, 0xe) == 0) {
        int row = AtoI(name + 0xe);
        Sprintf(result, "%d", mCounts[row] - 1);
    } else if (varcmp("SWS_test_delete", name)) {
        strcpy(result, sZero);
        if (mColumn != 0 || mColumn < mCounts[mRow]) {
            SWSRecord *record = mRecords[mRow][mColumn];
            if (record && !record->field_0x1c && !record->field_0x20 && record->mPerson &&
                (!record->mPerson->IsPet() || _globals.mEnablePlayerSelectablePets)) {
                record->mInteraction = GetInteractionFromID(record->mPerson, record->mInteractionID);
                if (record->mInteraction && !record->mInteraction->GetCancelled())
                    strcpy(result, sOne);
            }
        }
    } else if (varcmp("SWS_exists", name) || varcmp("SSH_exists", name)) {
        mMovieExists = true;
        strcpy(result, sLoaded);
    }
    strlen(result);
    return (int)result;
}

void SWSTarget::Update()
{
    if (_globals.field_0x4c4 || _gd.mG2DShown) {
        if (mWantActive)
            mWantActive = false;
    }
    if (mMovieExists && mLoaded) {
        if (mTimer > 0.0f)
            mTimer -= _dt;
        if (!mBusy && mTimer <= 0.0f) {
            if (mWantActive) {
                if (!mActive && GetObjectModule() &&
                    GetObjectModule()->IsSelectionSwitchingAllowed() && _globals.mPlayerPerson) {
                    H2DTarget::IncPause(false);
                    ActionMenu *menu = _gd.mHud->mActionMenu;
                    if (menu)
                        menu->CloseMenuInline(false);
                    CURTarget::Instance()->DelVisibilityRef(mCursorRef,
                                                            "SWSTarget::Update - Loading");
                    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x4b);
                    InitSimSwitcher();
                    _gpAptViewer->NewCallFunction("swsShow", 0, 0, 0);
                    mBusy = true;
                    mActive = true;
                    PushControllerButtonFilter();
                }
            } else if (mActive) {
                _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x4b);
                _gpAptViewer->NewCallFunction("swsHide", 0, 0, 0);
                PopControllerButtonFilter();
                CURTarget::Instance()->AddVisibilityRef(mCursorRef,
                                                        "SWSTarget::Update - Unloading");
                mBusy = true;
            }
        }
    }
}

// The next entry of the row being filled: its picture is the shader, the icon, or a stand-in.
void SWSTarget::AddAction(const Interaction *action, const BString2 &name, u32 icon, ERShader *shader,
                          u32 insertGUID)
{
    if (action->HasID() && mLoadRow < 6 && mLoadColumn < 9 &&
        mRecords[mLoadRow][mLoadColumn] == 0) {
        SWSRecord *record = new SWSRecord(mLoadPerson, action, name, icon, shader, false);
        mRecords[mLoadRow][mLoadColumn] = record;
        record->mWidget = sWidgetNames[mLoadRow][mLoadColumn];
        if (record->mShader)
            Install2DObject(record->mWidget, (ERShader *)record->mShader, 0);
        else if (record->field_0x10)
            Install2DObject(record->mWidget, record->field_0x10, 0);
        else
            Install2DObject(record->mWidget, 0x9f93ff74, 0);
        mLoadColumn++;
    }
}

void SWSTarget::AddFakeAction(const BString2 &name, u32 icon, ERShader *shader)
{
    if (mLoadRow < 6 && mLoadColumn < 9 && mRecords[mLoadRow][mLoadColumn] == 0) {
        SWSRecord *record = new SWSRecord(mLoadPerson, 0, name, icon, shader, true);
        mRecords[mLoadRow][mLoadColumn] = record;
        record->mWidget = sWidgetNames[mLoadRow][mLoadColumn];
        if (record->mShader)
            Install2DObject(record->mWidget, (ERShader *)record->mShader, 0);
        else if (record->field_0x10)
            Install2DObject(record->mWidget, record->field_0x10, 0);
        else
            Install2DObject(record->mWidget, 0x9f93ff74, 0);
        mLoadColumn++;
    }
}

static const u16 sSpace[] = { ' ', 0 };

// One row for each member of the player's family: the Sim, then what it has queued, or one
// entry that says why it can't be played: a ghost, at work, away or not selectable.
// 7 of 589 words differ: the stack slots that hold the addresses of mCounts and mRecords
// (0x48 and 0x44) are swapped. Tried: a row pointer, both loop counters declared first, the inner
// loop counting down, the count cleared in the inner loop's head, a pointer to the whole array.
#ifdef NON_MATCHING
void SWSTarget::InitSimSwitcher()
{
    for (int row = 0; row < 6; row++) {
        mCounts[row] = 0;
        for (int column = 0; column < 9; column++)
            mRecords[row][column] = 0;
    }

    cXPerson *player = _globals.mPlayerPerson;
    mSelectedPerson = player;
    bool found = false;
    Family *family = GetNeighborhood()->GetFamily(_gd.GetSelectedFamily());
    int guid = family->GetIndexedMember(0)->mGUID;
    Neighbor *first = GetNeighborhood()->FindNeighborByGUID(guid);
    cXPerson *person = player;
    int tries = 6;
    do {
        if (person->GetNeighbor() == first)
            found = true;
        else
            person = _globals.FindNextSelectablePerson(person, true);
        tries--;
    } while (!found && person && person != player && tries);
    mLoadPerson = found ? person : player;
    family = mLoadPerson->GetNeighbor()->GetFamily();

    mLoadRow = 0;
    for (int i = 0; i < family->CountMembers(); i++) {
        int memberGUID = family->GetIndexedMember(i)->mGUID;
        Neighbor *neighbor = GetNeighborhood()->FindNeighborByGUID(memberGUID);
        mLoadPerson = 0;
        if (neighbor)
            mLoadPerson = neighbor->mPerson;
        BString2 name;
        ERShader *shader = 0;
        mLoadColumn = 0;
        if (neighbor) {
            neighbor->GetSelector()->GetThumbnail(&shader);
            if (shader)
                Install2DObject(sWidgetNames[mLoadRow][mLoadColumn], shader, 0);
            else
                Install2DObject(sWidgetNames[mLoadRow][mLoadColumn], 0x9f93ff74, 0);
            BString2 firstName(neighbor->GetSelector()->GetUserName());
            BString2 lastName(neighbor->GetSelector()->GetUserLastName());
            name.assign(firstName, 0, 0xFFFFFFFFUL);
            name.append(sSpace);
            name.append(lastName, 0, 0xFFFFFFFFUL);
        } else {
            Install2DObject(sWidgetNames[mLoadRow][mLoadColumn], 0x9f93ff74, 0);
        }
        const Interaction *interaction = 0;
        SWSRecord *record =
            new SWSRecord(mLoadPerson, interaction, name, 0, shader, false, 0);
        if (shader) {
            ((EResource *)shader)->DelRef();
            shader = 0;
        }
        mRecords[mLoadRow][mLoadColumn] = record;
        mLoadColumn++;
        if (mLoadPerson)
            mLoadPerson->SendActionQueueToSimSwitcher();
        if (mLoadColumn < 9) {
            if (neighbor && neighbor->IsGhost()) {
                mNames[mLoadRow] = _globals.GetNewUIString("death_daisy", 0);
                AddFakeAction(mNames[mLoadRow], 0xcfe35f01, 0);
            } else if (neighbor && neighbor->GetNeighborPersonData(0x20)) {
                if (neighbor->mPerson && neighbor->mPerson->IsAtWork()) {
                    switch (neighbor->GetNeighborPersonData(0x20)) {
                    case 1:
                    default:
                        if (neighbor->mPerson->IsMale())
                            mNames[mLoadRow] = _globals.GetPDAString("job_collector_m");
                        else
                            mNames[mLoadRow] = _globals.GetPDAString("job_collector_f");
                        AddFakeAction(mNames[mLoadRow], 0x617b9f53, 0);
                        break;
                    case 2:
                        if (neighbor->mPerson->IsMale())
                            mNames[mLoadRow] = _globals.GetPDAString("job_cook_m");
                        else
                            mNames[mLoadRow] = _globals.GetPDAString("job_cook_f");
                        AddFakeAction(mNames[mLoadRow], 0x94598c5d, 0);
                        break;
                    case 4:
                        if (neighbor->mPerson->IsMale())
                            mNames[mLoadRow] = _globals.GetPDAString("job_fisherman_m");
                        else
                            mNames[mLoadRow] = _globals.GetPDAString("job_fisherman_f");
                        AddFakeAction(mNames[mLoadRow], 0xa79d958a, 0);
                        break;
                    case 5:
                        if (neighbor->mPerson->IsMale())
                            mNames[mLoadRow] = _globals.GetPDAString("job_gatherer_m");
                        else
                            mNames[mLoadRow] = _globals.GetPDAString("job_gatherer_f");
                        AddFakeAction(mNames[mLoadRow], 0x520a0d84, 0);
                        break;
                    }
                }
            } else if (mLoadPerson && mLoadPerson->GetMotive(5) <= -99.0f) {
                mNames[mLoadRow] = _globals.GetNewUIString("off_lot", 0);
                AddFakeAction(mNames[mLoadRow], 0x42fc76fd, 0);
            } else if (!mLoadPerson || !mLoadPerson->IsSelectableByPlayer() ||
                       !mLoadPerson->IsInWorldOutOfLine()) {
                mNames[mLoadRow] = _globals.GetNewUIString("off_lot", 0);
                AddFakeAction(mNames[mLoadRow], 0xebed3e8e, 0);
            }
        }
        mCounts[mLoadRow] = mLoadColumn;
        mLoadRow++;
    }

    mNumSims = mLoadRow;
    mHighlightStart = 0;
    found = false;
    do {
        if (player == mRecords[mHighlightStart][0]->mPerson)
            found = true;
        else
            mHighlightStart++;
    } while (!found && mHighlightStart < 6 && mHighlightStart < mNumSims &&
             mRecords[mHighlightStart] && mRecords[mHighlightStart][0] &&
             mRecords[mHighlightStart][0]->mPerson);
}
#endif

SWSTarget::SWSTarget()
    : mMovieExists(false), mActive(false), mWantActive(false), mButtonFilter(0), mSelectedPerson(0),
      mBusy(false), mLoadRow(0), mLoadColumn(0), mRow(0), mColumn(0), mNumSims(0),
      mHighlightStart(0), mLoaded(false)
{
    mTimer = 1.0f;
    UI_OBJECT_FUNCTORS(SWSTarget);
    mBankName = "SWSTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("SWS_exists");
    InstallGetVariableCommand("SSH_exists");
    InstallGetVariableCommand("SWS_sim_count");
    InstallGetVariableCommand("SWS_highlight_start");
    InstallGetVariableCommand("SWS_act_count_0");
    InstallGetVariableCommand("SWS_act_count_1");
    InstallGetVariableCommand("SWS_act_count_2");
    InstallGetVariableCommand("SWS_act_count_3");
    InstallGetVariableCommand("SWS_act_count_4");
    InstallGetVariableCommand("SWS_act_count_5");
    InstallGetVariableCommand("SWS_test_delete");
    InstallSetVariableCommand("SWS_highlight");
    InstallSetVariableCommand("SWS_delete_action");
    InstallSetVariableCommand("SWS_show_callback");
    InstallSetVariableCommand("SWS_hide_callback");
    InstallSetVariableCommand("SWS_loaded");
    InstallGetLocalizableCommand("SWS_title");
    InstallGetLocalizableCommand("SWS_action");
    InstallGetLocalizableCommand("SWS_aqn_0");
    InstallGetLocalizableCommand("SWS_aqn_1");
    InstallGetLocalizableCommand("SWS_aqn_2");
    InstallGetLocalizableCommand("SWS_aqn_3");
    InstallGetLocalizableCommand("SWS_aqn_4");
    InstallGetLocalizableCommand("SWS_aqn_5");
    InstallGetLocalizableCommand("SWS_aqn_6");
    InstallGetLocalizableCommand("SWS_aqn_7");
    Install2DObject("SWS_dpad_shdr", 0x173B68F8, 0);
    Install2DObject("SWS_sn", 0xDD35680E, 0);
    Install2DObject("SWS_sh", 0x3E8D4B55, 0);
    Install2DObject("SWS_sd", 0x3ABEFC5A, 0);
    InstallAudio("SWS_NAVIGATE", 0x4332346A);
    InstallAudio("SWS_DELETE", 0x48AE94F);
    InstallAudio("SWS_NODELETE", 0x2AAFF358);
    InstallAudio("SWS_SIMSELECTED", 0x374BDCEA);
    InstallAudio("SWS_OPEN", 0x649E20F6);
    InstallAudio("SWS_CLOSE", 0xA9FA57FC);
    for (int i = 0; i < 6; i++) {
        mCounts[i] = 0;
        for (int j = 0; j < 9; j++)
            mRecords[i][j] = 0;
    }
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x4C);
}
