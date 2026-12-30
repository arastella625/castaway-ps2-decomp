#include "game/ui/targets/s2c/R2LTarget.h"
#include "common/EASTLVector.h"
#include "game/simulator/core/HoodManager.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "game/simulator/core/UIDialogInline.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "game/level/EResource.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/GameData.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

R2LTarget::R2LTarget() : mRecords(0)
{
    UI_OBJECT_FUNCTORS(R2LTarget);
    mBankName = "R2LTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    mFilter = pushAptButtonFilterALL("R2LTarget");
    InstallGetVariableCommand("R2L_exists");
    InstallGetVariableCommand("R2L_TotInv");
    InstallSetVariableCommand("R2L_ShadToItem");
    InstallSetVariableCommand("R2L_Hi");
    InstallSetVariableCommand("R2L_ShadMax");
    InstallSetVariableCommand("R2L_ShowHelp");
    InstallGetLocalizableCommand("R2L_FullName");
    InstallGetLocalizableCommand("R2L_Description");
    InstallGetLocalizableCommand("R2L_RelationshipValue");
    InstallGetLocalizableCommand("R2L_RelationshipLevel");
    InstallGetLocalizableCommand("R2L_Title");
    for (int i = 0; i < 20; i++) {
        mShown[i] = 0;
        InstallGetLocalizableCommand(sValueNames[i]);
    }
    Install2DObject("R2L_TabIcon0", 0xD69F7A5C, 0);
    for (int i = 0; i < 20; i++) {
        Install2DObject(sHeadNames[i], 0x9F93FF74, 0);
        Install2DObject(sLevelNames[i], 0x9F93FF74, 0);
    }
    InstallAudio("R2L_SndBrowse", 0x6A7A1517);
    InstallAudio("R2L_SndCancel", 0x76D81C2A);
    mSelection = -1;
    mListOffset = 0;
    mValue = 0;
    SetupRelationships();
    mLevel = 4;
}

// Wii also turns off analog-only navigation, sets a UIDB flag and drops its cursor reference
// here; PS2 does none of those.
R2LTarget::~R2LTarget()
{
    if (mRecords) {
        delete[] mRecords;
        mRecords = 0;
    }
    mTotalInventory = 0;
    if (mFilter) {
        UIObjectBase::popAptButtonFilter(mFilter);
        mFilter = 0;
    }
    UIObjectBaseClean();
}

static const u16 sSpace[] = { ' ', 0 };

// Flash's commands: the highlighted record, and which record a slot shows.
void R2LTarget::SetVariable(const char *name, const char *value)
{
    if (varcmp("R2L_Hi", name)) {
        int selection = 0;
        Sscanf(value, "%d", &selection);
        ChangeSelection(selection);
    } else if (varcmp("R2L_ShadToItem", name)) {
        int slot = 0;
        int item = 0;
        Sscanf(value, "%d,%d", &slot, &item);
        if (item >= 0 && item < mTotalInventory) {
            if (slot >= 0 && slot < 20) {
                mShown[slot] = item;
                R2LRecord *record = &mRecords[item];
                record->mNeighbor->GetSelector()->GetThumbnail(&record->mThumbnail);
                if (record->mThumbnail) {
                    Install2DObject(sHeadNames[slot], record->mThumbnail, 0);
                    ((EResource *)record->mThumbnail)->DelRef();
                } else {
                    Install2DObject(sHeadNames[slot], 0x9f93ff74, 0);
                }
                int level = -1;
                Neighbor *neighbor = _gd.GetPlayer()->GetSelectedNeighbor();
                if (neighbor && record->mNeighbor)
                    level = neighbor->CalculateRelationshipLevel(record->mNeighbor);
                if (level >= 0 && level < 10)
                    Install2DObject(sLevelNames[slot], sIconHappyFaceShaders[level], 0);
                else
                    Install2DObject(sLevelNames[slot], 0x9f93ff74, 0);
            }
        } else if (slot >= 0 && slot < 20) {
            Install2DObject(sHeadNames[slot], 0x9f93ff74, 0);
            Install2DObject(sLevelNames[slot], 0x9f93ff74, 0);
        }
    } else if (varcmp("R2L_ShadMax", name)) {
    } else if (varcmp("R2L_ShowHelp", name)) {
        SpawnSummaryDialog();
    }
}

int R2LTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strncmp("R2L_gVal", name, 8) == 0) {
        int slot = 0;
        Sscanf(name, "R2L_gVal%d", &slot);
        int item = mShown[slot];
        if (item >= 0 && item < mTotalInventory) {
            R2LRecord *record = &mRecords[item];
            u16 number[32];
            if (makeNumberString(record->mValue, number) == 1)
                ewcscpy(text, number);
        }
    } else if (varcmp("R2L_FullName", name)) {
        if (mTotalInventory == 0) {
            ewcscpy(text, _globals.GetPDAString("rel_none_name"));
        } else if (mSelection != -1 && mSelection < mTotalInventory) {
            R2LRecord *record = &mRecords[mSelection];
            BString2 fullName = record->field_0xc + (u16)' ';
            fullName += record->field_0x10;
            fullName.length();
            ewcscpy(text, fullName.c_str());
        }
    } else if (varcmp("R2L_Description", name)) {
        if (mTotalInventory == 0)
            ewcscpy(text, _globals.GetPDAString("rel_none_desc"));
        else if (mSelection != -1 && mSelection < mTotalInventory)
            ewcscpy(text, field_0xec.c_str());
    } else if (varcmp("R2L_RelationshipValue", name)) {
        if (mSelection >= 0 && mSelection < mTotalInventory) {
            u16 number[32];
            if (makeNumberString(mValue, number) == 1)
                ewcscpy(text, number);
        }
    } else if (varcmp("R2L_RelationshipLevel", name)) {
        if (mSelection >= 0 && mSelection < mTotalInventory) {
            R2LRecord *record = &mRecords[mSelection];
            if (record->mIsMaster) {
                ewcscpy(text, _globals.GetPDAString("rel_master"));
            } else if (record->mIsMine) {
                ewcscpy(text, _globals.GetPDAString("rel_mine"));
            } else {
                switch (mLevel) {
                case 2:
                    ewcscpy(text, _globals.GetPDAString("rel_archenemy"));
                    break;
                case 3:
                    ewcscpy(text, _globals.GetPDAString("rel_enemy"));
                    break;
                case 4:
                    ewcscpy(text, _globals.GetPDAString("rel_neutral"));
                    break;
                case 6:
                    ewcscpy(text, _globals.GetPDAString("rel_friend"));
                    break;
                case 7:
                    ewcscpy(text, _globals.GetPDAString("rel_bestfriend"));
                    break;
                case 8:
                    ewcscpy(text, _globals.GetPDAString("rel_crush"));
                    break;
                case 9:
                    ewcscpy(text, _globals.GetPDAString("rel_lover"));
                    break;
                }
            }
        }
    } else if (varcmp("R2L_Title", name)) {
        ewcscpy(text, _globals.GetPDAString("header_relationships"));
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}

void R2LTarget::ChangeSelection(int selection)
{
    mSelection = selection;
    if (selection >= mTotalInventory || selection < 0) {
        Install2DObject("R2L_RelationshipLevelIcon", 0x9f93ff74, 0);
        Install2DObject("R2L_Person2D", 0x9f93ff74, 0);
    }
    const RelationshipTable *row = 0;
    if (selection >= 0 && selection < mTotalInventory)
        row = _globals.GetRelationshipTableRow(mRecords[selection].mTableID);
    if (row)
        field_0xec = row->mDescription;
    else
        field_0xec = sSpace;
    R2LRecord *record = 0;
    if (selection >= 0 && selection < mTotalInventory) {
        record = &mRecords[mSelection];
        mValue = record->mValue;
        Neighbor *neighbor = _gd.GetPlayer()->GetSelectedNeighbor();
        if (neighbor && record->mNeighbor)
            mLevel = neighbor->CalculateRelationshipLevel(record->mNeighbor);
        else
            mLevel = (u32)-1;
    } else {
        mLevel = (u32)-1;
    }
    if ((int)mLevel == -1)
        Install2DObject("R2L_RelationshipLevelIcon", 0x9f93ff74, 0);
    else if (record && record->mIsMaster)
        Install2DObject("R2L_RelationshipLevelIcon", 0x15f5dab6, 0);
    else if (record && record->mIsMine)
        Install2DObject("R2L_RelationshipLevelIcon", 0x66aff740, 0);
    else
        Install2DObject("R2L_RelationshipLevelIcon", sIconHappyFaceShaders[mLevel], 0);
    if (row && row->mPicture) {
        Install2DObject("R2L_Person2D", row->mPicture, 0);
    } else if (record) {
        bool installed = false;
        if (record->mNeighbor) {
            ERShader *thumbnail = 0;
            record->mNeighbor->GetSelector()->GetThumbnail(&thumbnail);
            if (thumbnail) {
                Install2DObject("R2L_Person2D", thumbnail, 0);
                ((EResource *)thumbnail)->DelRef();
                installed = true;
            }
        }
        if (!installed)
            Install2DObject("R2L_Person2D", 0x9f93ff74, 0);
    } else {
        Install2DObject("R2L_Person2D", 0x9f93ff74, 0);
    }
}

void R2LTarget::SpawnSummaryDialog()
{
}

// A string array, not a literal: strcpy from a literal is expanded inline, and the game calls it.
static const char sLoaded[] = "loaded";

int R2LTarget::GetVariable(const char *name)
{
    char *result = (char *)SimsAptMalloc(0x20);
    result[0] = 0;
    if (varcmp("R2L_TotInv", name))
        Sprintf(result, "%d", mTotalInventory);
    else if (strcmp("R2L_exists", name) == 0)
        strcpy(result, sLoaded);
    strlen(result);
    return (int)result;
}

void R2LTarget::Update()
{
}

void R2LTarget::onHelpDialogSelection(int selection)
{
}

int sort_records_by_name(const void *a, const void *b)
{
    const R2LRecord *first = (const R2LRecord *)a;
    const R2LRecord *second = (const R2LRecord *)b;
    if (first == second)
        return 0;
    int member1 = _globals.mPlayerPerson->GetNeighbor()->GetFamily()->TestMember(first->mNeighbor->GetGUID());
    int member2 = _globals.mPlayerPerson->GetNeighbor()->GetFamily()->TestMember(second->mNeighbor->GetGUID());
    bool person1 = first->mNeighbor->mPerson != 0;
    bool person2 = second->mNeighbor->mPerson != 0;
    if (person1 && !person2)
        return -1;
    if (person2 && !person1)
        return 1;
    if (member1 && !member2)
        return -1;
    if (member2 && !member1)
        return 1;
    int order;
    if (member1 && member2) {
        order = first->mNeighbor->GetID() - second->mNeighbor->GetID();
    } else {
        order = ewcscmp(first->field_0xc.c_str(), second->field_0xc.c_str());
        if (order == 0)
            order = ewcscmp(first->field_0x10.c_str(), second->field_0x10.c_str());
    }
    return order;
}

// The tab's icon, lit while the tab is the open one.
void R2LTarget::SetTabState(bool selected)
{
    if (selected)
        Install2DObject("R2L_TabIcon0", 0x7FC7440D, 0);
    else
        Install2DObject("R2L_TabIcon0", 0xD69F7A5C, 0);
}

// Fills the list with everyone the player's Sim knows and selects the first.
void R2LTarget::SetupRelationships()
{
    mTotalInventory = 0;
    cXPerson *player = _globals.mPlayerPerson;
    if (player) {
        eastl::vector<Neighbor *, eastl::allocator> people = eastl::allocator();
        HoodManager::GetRelatedPeople(0, player, &people);
        Neighbor *self = GetNeighborhood()->FindNeighborByGUID(player->GetGUID());
        int i;
        for (i = 0; i < (int)people.size(); i++)
            mTotalInventory++;
        int count = 0;
        if (mRecords)
            delete[] mRecords;
        mRecords = new R2LRecord[mTotalInventory];
        for (i = 0; i < (int)people.size(); i++) {
            Neighbor *other = people[i];
            if (!self->GetRelationship(other, mRecords[count].mValue))
                mRecords[count].mValue = 0;
            mRecords[count].mTableID = other->GetGUID();
            mRecords[count].field_0xc = other->GetSelector()->GetUserName();
            mRecords[count].field_0x10 = other->GetSelector()->GetUserLastName();
            mRecords[count].mNeighbor = other;
            mRecords[count].mThumbnail = 0;
            mRecords[count].mIsMarried = self->IsMarriedTo(other);
            if (other) {
                mRecords[count].mIsMaster = other->IsMasterTo(self);
                mRecords[count].mIsMine = other->IsMineTo(self);
                mRecords[count].mIsPack = other->IsPackTo(self);
            }
            count++;
        }
        qsort(mRecords, mTotalInventory, sizeof(R2LRecord), sort_records_by_name);
        if (mTotalInventory > 0)
            ChangeSelection(0);
    }
}
