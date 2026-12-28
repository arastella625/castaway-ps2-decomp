#include "game/ui/targets/tsc5/RSPTarget.h"
#include "engine/graphics/ERShader.h"
#include "common/EASTLVector.h"
#include "game/simulator/core/HoodManager.h"
#include "common/StringFunctions.h"
#include "game/AptViewer.h"
#include "base/core/ewcs.h"
#include "common/EGlobal.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIScreenManager.h"

// The game's copy is TutorialGUIManager's (0x4CFCB8); see TIRTarget.cpp.
static const char sLoaded[] = "loaded";

int RSPTarget::GetVariable(const char *name)
{
    char *value = (char *)SimsAptMalloc(0x20);
    value[0] = 0;
    if (strcmp("RSP_hilite", name) == 0) {
        Sprintf(value, "%d", mHilite);
    } else if (strcmp("RSP_exists", name) == 0) {
        mExists = 1;
        strcpy(value, sLoaded);
    }
    strlen(value);
    return (int)value;
}

// The test is the source's: with a bare delete[] the store of 0 is made on both paths.
RSPTarget::~RSPTarget()
{
    if (mEntries) {
        delete[] mEntries;
        mEntries = 0;
    }
    _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x3e);
    UIObjectBaseClean();
}

static const u16 sSpace[] = { ' ', 0 };
static const u16 sUnderscore[] = { '_', 0 };

// RSP_rel<n> is entry n's number; RSP_pu<n> its two strings joined by '_'. Past the list, a
// space.
int RSPTarget::GetLocalizable(const char *name)
{
    u16 *text = (u16 *)SimsAptMalloc(0x2000);
    text[0] = 0;
    if (strncmp("RSP_rel", name, 7) == 0) {
        int index = 0;
        Sscanf(name, "RSP_rel%d", &index);
        if (mEntries != 0 && index < mNumEntries) {
            char number[16];
            RSPEntry *entry = &mEntries[index];
            Sprintf(number, "%d", entry->field_0xc);
            UTF8ToUCS2(number, strlen(number) + 1, text);
        } else {
            ewcscpy(text, sSpace);
        }
    } else if (strncmp("RSP_pu", name, 6) == 0) {
        int index = 0;
        Sscanf(name, "RSP_pu%d", &index);
        if (mEntries != 0 && index < mNumEntries) {
            RSPEntry *entry = &mEntries[index];
            ewcscpy(text, entry->field_0x18.c_str());
            ewcscat(text, sUnderscore);
            ewcscat(text, entry->field_0x1c.c_str());
        } else {
            ewcscpy(text, sSpace);
        }
    }
    ewcslen(text);
    UIQDTarget::UIQDSubstitutionStrings(text);
    ewcslen(text);
    u16 *result = (u16 *)SimsAptMalloc((ewcslen(text) + 1) * sizeof(u16));
    ewcscpy(result, text);
    SimsAptFreeFunc(text);
    return (int)result;
}
// Wii's shape: the player, the panel and the object module each checked in turn; a change of
// player or a pending change forces the refresh, otherwise the timer runs it.
void RSPTarget::UpdateRelationshipSidePanel()
{
    if (!mActive)
        return;
    if (!IsRelationshipSidePanelActive())
        return;
    if (!_globals.mPlayerPerson)
        return;
    if (!GetObjectModule())
        return;
    if (!GetObjectModule()->IsSelectionSwitchingAllowed())
        return;
    if (mPlayer != _globals.mPlayerPerson) {
        mDirty = 1;
        mPlayer = _globals.mPlayerPerson;
    }
    if (!(mRefreshTimer > 0.0f) && !mDirty)
        return;
    mRefreshTimer = mRefreshTimer - mRefreshStep;
    if (!(mRefreshTimer <= 0.0f) && !mDirty)
        return;
    mDirty = 0;
    mRefreshTimer = 10.0f;
    RefreshRelationships();
    char number[16];
    Sprintf(number, "%d", mNumEntries);
    _gpAptViewer->NewCallFunction("rspRefresh", 0, 0, 1, number);
}

int RSPTarget::IsRelationshipSidePanelActive()
{
    return mActive;
}

// The argument is unused on the Wii as well.
void RSPTarget::SetTextButtonPressed(bool pressed)
{
    mTextButtonPressed = 0;
}

void RSPTarget::RelationshipChangeOccured()
{
    mDirty = 1;
}
// Wii's body. The step grows by the frame time up to a cap; the cap's last bit is one above
// 0.4f's in both builds.
void RSPTarget::Update()
{
    if (mExists) {
        if (mShown && !mActive) {
            if (mNumEntries == 0)
                RefreshRelationships();
            char number[16];
            Sprintf(number, "%d", mNumEntries);
            _gpAptViewer->NewCallFunction("rspShow", 0, 0, 3, number, "0", "0");
            mActive = 1;
        } else if (!mShown && mActive) {
            _gpAptViewer->NewCallFunction("rspHide", 0, 0, 0);
            mActive = 0;
        }
        if (mTextButtonPressed != mTextShown) {
            if (mTextButtonPressed) {
                _gpAptViewer->NewCallFunction("rspShowText", 0, 0, 0);
                mTextShown = 1;
            } else {
                _gpAptViewer->NewCallFunction("rspHideText", 0, 0, 0);
                mTextShown = 0;
            }
        }
        mRefreshStep = mRefreshStep + _dt;
        if (mRefreshStep > 0.40000004f)
            mRefreshStep = 0.40000004f;
    }
}

void RSPTarget::ShowRelationshipSidePanel()
{
    mShown = 1;
    mNumEntries = 0;
    mDirty = 1;
}

int RSPTarget::HideRelationshipSidePanel()
{
    int shown = mShown;
    mShown = 0;
    mTextButtonPressed = 0;
    return shown;
}

int sort_records_by_relationship(const void *a, const void *b)
{
    if (a == b)
        return 0;
    return ((const RSPEntry *)b)->field_0xc - ((const RSPEntry *)a)->field_0xc;
}

int sort_records_by_distance(const void *a, const void *b)
{
    const RSPEntry *first = (const RSPEntry *)a;
    const RSPEntry *second = (const RSPEntry *)b;
    if (first == second)
        return 0;
    int member1 = _globals.mPlayerPerson->GetNeighbor()->GetFamily()->TestMember(first->mNeighbor->GetGUID());
    int member2 = _globals.mPlayerPerson->GetNeighbor()->GetFamily()->TestMember(second->mNeighbor->GetGUID());
    bool person1 = first->mNeighbor->mPerson != 0;
    bool person2 = second->mNeighbor->mPerson != 0;
    if (person1 && person2)
        return first->mDistance - second->mDistance;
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
        order = ewcscmp(first->field_0x18.c_str(), second->field_0x18.c_str());
        if (order == 0)
            order = ewcscmp(first->field_0x1c.c_str(), second->field_0x1c.c_str());
    }
    return order;
}

// The eight portraits in the movie. Name ours.
extern const char *sRSPShaderNames[8]; // 0x4D4358

RSPTarget::RSPTarget()
    : mExists(0), mActive(0), mShown(0), mTextButtonPressed(0), mTextShown(0), mEntries(0),
      mTotalEntries(0), mNumEntries(0), mDirty(0), mRefreshTimer(20.0f), mRefreshStep(0.0f), mHilite(8)
{
    UI_OBJECT_FUNCTORS(RSPTarget);
    mBankName = "RSPTarget";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallGetVariableCommand("RSP_exists");
    InstallGetVariableCommand("RSP_hilite");
    InstallGetLocalizableCommand("RSP_rel0");
    InstallGetLocalizableCommand("RSP_rel1");
    InstallGetLocalizableCommand("RSP_rel2");
    InstallGetLocalizableCommand("RSP_rel3");
    InstallGetLocalizableCommand("RSP_rel4");
    InstallGetLocalizableCommand("RSP_rel5");
    InstallGetLocalizableCommand("RSP_rel6");
    InstallGetLocalizableCommand("RSP_rel7");
    InstallGetLocalizableCommand("RSP_pu0");
    InstallGetLocalizableCommand("RSP_pu1");
    InstallGetLocalizableCommand("RSP_pu2");
    InstallGetLocalizableCommand("RSP_pu3");
    InstallGetLocalizableCommand("RSP_pu4");
    InstallGetLocalizableCommand("RSP_pu5");
    InstallGetLocalizableCommand("RSP_pu6");
    InstallGetLocalizableCommand("RSP_pu7");
    for (int i = 0; i < 8; i++)
        Install2DObject(sRSPShaderNames[i], 0x9F93FF74, 0);
    _globals.mScreenManager->LoadUIScreen((UIScreenID)0x3E);
}

// The up to eight people on the lot nearest to the player's Sim, by relationship.
void RSPTarget::RefreshRelationships()
{
    for (int i = 0; i < 8; i++)
        Install2DObject(sRSPShaderNames[i], 0x9F93FF74, 0);
    mTotalEntries = 0;
    cXPerson *player = _globals.mPlayerPerson;
    if (player) {
        cXPerson *partner = player->GetInteractionPerson();
        eastl::vector<Neighbor *, eastl::allocator> people = eastl::allocator();
        HoodManager::GetRelatedPeople(0, player, &people);
        Neighbor *self = GetNeighborhood()->FindNeighborByGUID(player->GetGUID());
        int i;
        for (i = 0; i < (int)people.size(); i++) {
            if (people[i]->GetNeighborPersonData(0x28))
                mTotalEntries++;
        }
        mNumEntries = 0;
        if (mEntries)
            delete[] mEntries;
        mEntries = 0;
        if (mTotalEntries) {
            int count = 0;
            mEntries = new RSPEntry[mTotalEntries];
            for (i = 0; i < (int)people.size(); i++) {
                Neighbor *other = people[i];
                if (other->GetNeighborPersonData(0x28)) {
                    if (!self->GetRelationship(other, mEntries[count].field_0xc))
                        mEntries[count].field_0xc = 0;
                    mEntries[count].mGUID = other->GetGUID();
                    mEntries[count].field_0x18 = other->GetSelector()->GetUserName();
                    mEntries[count].field_0x1c = other->GetSelector()->GetUserLastName();
                    mEntries[count].mNeighbor = other;
                    mEntries[count].mIsMarried = self->IsMarriedTo(other);
                    mEntries[count].mThumbnail = 0;
                    if (other->mPerson)
                        mEntries[count].mDistance =
                            other->mPerson->GetLocationRef().SquareDist(player->GetLocationRef());
                    count++;
                }
            }
            qsort(mEntries, mTotalEntries, sizeof(RSPEntry), sort_records_by_distance);
            mNumEntries = people.size() > 8 ? 8 : people.size();
            i = 0;
            do {
                if (mEntries[i].mNeighbor->mPerson == 0)
                    mNumEntries = i;
                i++;
            } while (i < mNumEntries);
            if (mNumEntries) {
                qsort(mEntries, mNumEntries, sizeof(RSPEntry), sort_records_by_relationship);
                mHilite = 8;
                for (i = 0; i < mNumEntries; i++) {
                    RSPEntry *entry = &mEntries[i];
                    ERShader *thumbnail = 0;
                    entry->mNeighbor->GetSelector()->GetThumbnail(&thumbnail);
                    if (thumbnail) {
                        Install2DObject(sRSPShaderNames[i], thumbnail, 0);
                        thumbnail->DelRef();
                    }
                    if (partner && partner->GetNeighbor() == entry->mNeighbor)
                        mHilite = i;
                }
            }
        }
    }
}
