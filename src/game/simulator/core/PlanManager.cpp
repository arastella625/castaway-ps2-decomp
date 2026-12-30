#include "game/simulator/core/Plan.h"

#include "common/ERQuickdata.h"
#include "common/ReconBuffer.h"
#include "game/QuickdataTable.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/ui/core/UIAUDIO.h"

// The map's and its iterator's functions that the game has out of line, as in
// EResourceManager.cpp.
typedef PlanManager::PlanMap::Base PlanMapBase;
typedef PlanMapBase::iterator PlanMapIterator;
template <> PlanMapIterator::rbtree_iterator(const PlanMapIterator::node_type *node);
template <> PlanMapIterator::rbtree_iterator(const PlanMapIterator &other);
template <> PlanMapBase::value_type &PlanMapIterator::operator*() const;
template <> PlanMapIterator PlanMapBase::base_type::find(const s16 &key);
template <> PlanMapIterator PlanMapBase::base_type::lower_bound(const s16 &key);
template <> PlanMapIterator PlanMapBase::base_type::insert(PlanMapIterator position, const PlanMapBase::value_type &value);
template <> void PlanMapBase::base_type::DoNukeSubtree(PlanMapBase::node_type *node);
template <> void *PlanManager::PlanList::Pool::allocate(unsigned int size, unsigned int alignment, unsigned int offset);

// Wii: EdithDialogPrimitive::DoPlanThoughtBalloon. Its class is declared in a header of the UI.
class PlanBalloonDialog {
public:
    void DoPlanThoughtBalloon(int plan, int time); // 0x1EE898
};

static const u32 kPlanUnlockedSound = 0x8335FCBB;

// With the mask as an argument the test stays an AND and a compare, not a shift.
static inline bool HasRoom(int rooms, int mask)
{
    return (rooms & mask) != 0;
}

// Which plans are in a page of the plan book: by the plan's catalog category when it has one,
// else by what it makes.
int PlanManager::DoesPlanBelongInFilter(int filter, const Plan *plan, int objectKind)
{
    if (plan == 0)
        return 0;
    if (objectKind != 0 && !IsPlanMadeAtObject(plan, objectKind))
        return 0;
    if (filter == 0)
        return 1;
    if (plan->mCatalog && plan->mCatalog->mCategory > 0) {
        int category = plan->mCatalog->mCategory;
        switch (filter) {
        case 2:
            if (category >= 0x11 && category <= 0x17)
                return 1;
            break;
        case 18:
            if (category == 0x13)
                return 1;
            break;
        case 19:
            if (category == 0x18)
                return 1;
            break;
        case 20:
            if (category == 0x11)
                return 1;
            break;
        case 21:
            if (category == 0x12)
                return 1;
            break;
        case 22:
            if (category == 0x14)
                return 1;
            break;
        case 23:
            if (category == 0x16)
                return 1;
            break;
        case 24:
            if (category == 0x15)
                return 1;
            break;
        case 25:
            if (category == 0x17)
                return 1;
            break;
        case 16:
            if (category >= 2 && category <= 3)
                return 1;
            break;
        case 3:
            if (category == 1)
                return 1;
            break;
        case 10:
            if (category == 5)
                return 1;
            break;
        case 11:
            if (category == 6)
                return 1;
            break;
        case 12:
            if (category == 8)
                return 1;
            break;
        case 13:
            if (category == 7)
                return 1;
            break;
        case 14:
            if (category == 9)
                return 1;
            break;
        case 15:
            if (category == 10)
                return 1;
            break;
        case 17:
            if (category == 4)
                return 1;
            break;
        case 1:
            if (category >= 0xB && category <= 0x10)
                return 1;
            break;
        case 6:
            if (category == 0xC)
                return 1;
            break;
        case 5:
            if (category == 0x10)
                return 1;
            break;
        case 7:
            if (category == 0xD)
                return 1;
            break;
        case 8:
            if (category == 0xE)
                return 1;
            break;
        case 9:
            if (category == 0xF)
                return 1;
            break;
        case 4:
            if (category == 0xB)
                return 1;
            break;
        }
        return 0;
    }
    if (filter == 1) {
        if (plan->mType == 5)
            return 1;
        if (plan->mType == Plan::kObject) {
            ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(plan->mGUID);
            if (selector == 0)
                return 0;
            s16 kind = selector->GetDefinition()[0x45];
            if (kind != 0 && kind != 9)
                return 1;
            return 0;
        }
    }
    if (filter == 2)
        return plan->mType == Plan::kClothing;
    if (filter == 3) {
        if (plan->mType != Plan::kToken && plan->mType != Plan::kObjectAndToken)
            return 0;
        const InventoryTokens *token = InventoryItems::GetTokenFromIDOutOfLine(plan->mTokenID);
        if (token == 0)
            return 0;
        if (token->mFlags & 1)
            return 1;
    }
    u32 room = filter - 10;
    if (room < 8) {
        if (plan->mType != Plan::kObject)
            return 0;
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(plan->mGUID);
        if (selector == 0)
            return 0;
        s16 *definition = selector->GetDefinition();
        s16 kind = definition[0x45];
        if (kind == 0) {
            s16 rooms = definition[0x28];
            switch (room) {
            case 0:
                return (rooms & 1) != 0;
            case 1:
                return HasRoom(rooms, 0x80);
            case 3:
                return HasRoom(rooms, 2);
            case 4:
                return HasRoom(rooms, 0x10);
            case 5:
                return HasRoom(rooms, 8);
            case 6:
                return HasRoom(rooms, 0x40);
            }
            return 0;
        }
        if (kind == 9) {
            s16 rooms = definition[0x28];
            switch (filter) {
            case 12:
                return (rooms & 3) != 0;
            case 15:
                return (rooms & 0x30) != 0;
            }
        }
        return 0;
    }
    return 0;
}

// What the trees, the tiki and the rest of the game report. Some kinds unlock a plan straight
// off; the others give every locked plan a chance. The kinds are named in docs/formats/plans.md.
void PlanManager::SendNotification(s8 notification, s16 value, cXPerson *person)
{
    s16 kind = 0;
    int kindValue = value;
    bool unlocked = false;
    if (((person->mMiscFlags >> 1) & 1) == 0 && notification != 3 && notification != 6)
        return;
    switch (notification) {
    case 1:
        UnlockPlan(value, true, true);
        return;
    case 2:
        kind = 5;
        break;
    case 3: {
        kind = 4;
        gFixedWorld->UpdateRoomStyles();
        GetNeighborhood()->GetGoalAndUnlockData()->PlanMade(value);
        // A one-off plan can't be made again.
        const Plan *plan = GetPlanByID(value);
        if (plan && plan->mCatalog && plan->mCatalog->mCategory == 1 && plan->mID != 0x66 &&
            plan->mID != 0x1D9 && plan->mID != 0x1DA)
            RelockPlan(value);
        break;
    }
    case 4:
        kind = 2;
        GetNeighborhood()->GetGoalAndUnlockData()->ResourceHarvested(value);
        break;
    case 5: {
        kind = 3;
        cXObject *object = gObjectModule->GetObjectFromID(value);
        if (object == 0)
            return;
        kindValue = *(int *)&object->mSelector->GetMasterSelectorInline()->GetDefinition()[0xE];
        break;
    }
    case 6:
        kind = 6;
        LotManager::InstanceOutOfLine()->EventHappened(value);
        if (value == 3)
            GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kGoal, 0xDD);
        else if (value == 0xE)
            GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kGoal, 0x83);
        else if (value == 5)
            GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kGoal, 0xE7);
        else if (value == 7)
            GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kGoal, 0x1A5);
        else if (value == 0xD)
            GetNeighborhood()->GetGoalAndUnlockData()->GrantUnlock(IGoalUnlock::kGoal, 0x85);
        break;
    case 7:
        kind = 7;
        LotManager::InstanceOutOfLine()->LotEntered(value);
        break;
    case 10:
        LotManager::InstanceOutOfLine()->TransitionUsed(value);
        break;
    case 8: {
        kind = 8;
        cXObject *object = gObjectModule->GetObjectFromID(value);
        if (object == 0)
            return;
        kindValue = *(int *)&object->mSelector->GetDefinition()[0xE];
        break;
    }
    case 11:
        UnlockGroupPlan(value, true);
        return;
    }
    for (PlanList::iterator i = mLocked.begin(); i != mLocked.end();) {
        if ((*i)->TryToUnlockPlan(kind, kindValue, person)) {
            s16 id = (*i)->mID;
            i++;
            if (UnlockPlan(id, true, true))
                unlocked = true;
        } else {
            i++;
        }
    }
    if (unlocked)
        UIAUDIO::Instance()->PlaySound(kPlanUnlockedSound);
}

#ifdef NON_MATCHING
// 8 of 127 words: mBalloons' and mUnusedList's addresses have each other's register, s1 and s4.
// Clearing the balloon's two words in the body instead is 27. Naming the allocator, the last two
// words in the initialiser list and a chained assignment change nothing; a plain list with DoInit
// in the body is 51.
PlanManager::PlanManager() : mBalloons(eastl::allocator()), mBalloonTime(0), mBalloon(0)
{
    field_0x5e50 = 0;
    field_0x5e54 = 0;
    LoadPlans();
}

#endif

// Every row with an ID and something to make goes in one of the lists.
void PlanManager::LoadPlans()
{
    const ERQTable *table;
    GetTableOut(GetObjectFolder()->mDatabase, "Plans", &table);
    if (table) {
        for (u32 i = 0; i < table->count; i++) {
            const Plan *plan = &((const Plan *)table->rows)[i];
            if (plan->mID == 0)
                continue;
            if (plan->mGUID == 0 && plan->mTokenID == 0)
                continue;
            if (plan->UnlockedToStart()) {
                mIsUnlocked[plan->mID] = true;
                mUnlocked.push_back(plan);
            } else {
                mIsUnlocked[plan->mID] = false;
                mLocked.push_back(plan);
            }
        }
    }
}

// The first unlocked plan of a filter, or the next after one.
const Plan *PlanManager::GetPlan(int filter, const Plan *after, int objectKind)
{
    if (cheatShowAllPlans)
        return GetAnyPlan(filter, after, objectKind);
    PlanList::iterator i;
    i = mUnlocked.begin();
    if (after) {
        while (*i != after && i != mUnlocked.end())
            i++;
    }
    if (*i == after)
        i++;
    while (i != mUnlocked.end()) {
        if (i == mUnlocked.end())
            return 0;
        if (DoesPlanBelongInFilter(filter, *i, objectKind))
            return *i;
        i++;
    }
    return 0;
}

// The same for every plan, locked or not: the unlocked list, then the locked one.
const Plan *PlanManager::GetAnyPlan(int filter, const Plan *after, int objectKind)
{
    PlanList::iterator i;
    if (after == 0)
        mAnyPlanState = 0;
    if (mAnyPlanState == 0) {
        i = mUnlocked.begin();
        if (after) {
            while (*i != after && i != mUnlocked.end())
                i++;
        }
        if (*i == after)
            i++;
        while (i != mUnlocked.end()) {
            if (i == mUnlocked.end()) {
                mAnyPlanState = 1;
                after = 0;
                i = PlanList::iterator();
                break;
            }
            if (DoesPlanBelongInFilter(filter, *i, objectKind))
                return *i;
            i++;
        }
        if (i == mUnlocked.end()) {
            mAnyPlanState = 1;
            after = 0;
            i = PlanList::iterator();
        }
    }
    if (mAnyPlanState == 1) {
        i = mLocked.begin();
        if (after) {
            while (*i != after && i != mLocked.end())
                i++;
        }
        if (*i == after)
            i++;
        while (i != mLocked.end()) {
            if (i == mLocked.end()) {
                mAnyPlanState = 0;
                return 0;
            }
            if (DoesPlanBelongInFilter(filter, *i, objectKind))
                return *i;
            i++;
        }
    }
    return 0;
}

int PlanManager::IsPlanUnlocked(s16 id)
{
    if (cheatShowAllPlans)
        return mIsUnlocked.find(id) != mIsUnlocked.end();
    return mIsUnlocked[id];
}

const Plan *PlanManager::GetPlanByID(s16 id)
{
    PlanList::iterator i;
    if (mIsUnlocked[id] == true) {
        for (i = mUnlocked.begin(); i != mUnlocked.end(); i++) {
            if ((*i)->mID == id)
                return *i;
        }
    } else {
        for (i = mLocked.begin(); i != mLocked.end(); i++) {
            if ((*i)->mID == id)
                return *i;
        }
    }
    return 0;
}

const Plan *PlanManager::GetPlanByGUID(int guid)
{
    PlanList::iterator i;
    for (i = mUnlocked.begin(); i != mUnlocked.end(); i++) {
        if ((*i)->mGUID == guid)
            return *i;
    }
    for (i = mLocked.begin(); i != mLocked.end(); i++) {
        if ((*i)->mGUID == guid)
            return *i;
    }
    return 0;
}

const Plan *PlanManager::GetPlanByTokenID(s16 token)
{
    PlanList::iterator i;
    for (i = mUnlocked.begin(); i != mUnlocked.end(); i++) {
        if ((*i)->mType == Plan::kToken && (*i)->mTokenID == token)
            return *i;
    }
    for (i = mLocked.begin(); i != mLocked.end(); i++) {
        if ((*i)->mType == Plan::kToken && (*i)->mTokenID == token)
            return *i;
    }
    return 0;
}

// A save holds the IDs of the unlocked plans, in the list's order.
void PlanManager::DoStream(ReconBuffer *buffer, int version)
{
    s16 count;
    s16 i;
    if (buffer->field_0xc == 0) {
        LockEverything();
        buffer->Recon16(&count, 1);
        if (count > 0) {
            s16 *ids = new s16[count];
            buffer->Recon16(ids, count);
            for (i = 0; i < count; i++)
                UnlockPlan(ids[i], false, true);
            delete[] ids;
        }
    } else {
        count = mUnlocked.size();
        buffer->Recon16(&count, 1);
        PlanList::iterator plan = mUnlocked.begin();
        for (i = 0; i < count; i++) {
            s16 id = (*plan)->mID;
            buffer->Recon16(&id, 1);
            plan++;
        }
    }
}

void PlanManager::Reset()
{
    mUnlocked.clear();
    mLocked.clear();
    mIsUnlocked.clear();
    LoadPlans();
}

#ifdef NON_MATCHING
// 9 of 97 words: the node pop_front frees is in v1 and its neighbours in a0, the other way
// round from the game. Nothing else differs. The same 9 with the node named outside the loop or
// in it, typed, unlinked by hand, through DoErase, or with pop_front in do/while(0); erase(i) is
// 27, and a named plan or a reference to it 47 or more.
void PlanManager::LockEverything()
{
    while (mUnlocked.size()) {
        PlanList::iterator i = mUnlocked.begin();
        mIsUnlocked[(*i)->mID] = false;
        mLocked.push_back(*i);
        mUnlocked.pop_front();
    }
}

#endif

// 1 when the plan was locked until now.
int PlanManager::UnlockPlan(s16 id, bool a, bool quiet)
{
    if (mIsUnlocked[id] == true)
        return 0;
    for (PlanList::iterator i = mLocked.begin(); i != mLocked.end(); i++) {
        if ((*i)->mID == id) {
            mUnlocked.push_back(*i);
            mLocked.erase(i);
            mIsUnlocked[id] = true;
            if (!quiet)
                UIAUDIO::Instance()->PlaySound(kPlanUnlockedSound);
            return 1;
        }
    }
    return 0;
}

int PlanManager::UnlockGroupPlan(s16 group, bool quiet)
{
    bool unlocked = false;
    for (PlanList::iterator i = mLocked.begin(); i != mLocked.end();) {
        if ((*i)->mGroup == group) {
            mUnlocked.push_back(*i);
            // Emits nothing; see ListNodeBase::insert. Here the store after it stays below too.
            asm volatile("");
            mIsUnlocked[(*i)->mID] = true;
            i = mLocked.erase(i);
            unlocked = true;
        } else {
            i++;
        }
    }
    if (!unlocked)
        return 0;
    if (!quiet)
        UIAUDIO::Instance()->PlaySound(kPlanUnlockedSound);
    return 1;
}

void PlanManager::RelockPlan(s16 id)
{
    for (PlanList::iterator i = mUnlocked.begin(); i != mUnlocked.end(); i++) {
        if ((*i)->mID == id) {
            mIsUnlocked[(*i)->mID] = false;
            mLocked.push_back(*i);
            mUnlocked.erase(i);
            return;
        }
    }
}

// The queue of thought balloons, each up for 0x7D0, 0x2A a call.
void PlanManager::Update()
{
    if (mBalloon) {
        mBalloonTime -= 0x2A;
        if (mBalloonTime > 0)
            return;
        mBalloon = 0;
        mBalloonTime = 0;
    }
    if (mBalloons.size()) {
        eastl::list<int, eastl::allocator>::iterator i = mBalloons.begin();
        int plan = *i;
        (*(PlanBalloonDialog **)_globals.field_0x1f4)->DoPlanThoughtBalloon(plan, 0x7D0);
        mBalloonTime = 0x7D0;
        mBalloon = plan;
        mBalloons.pop_front();
    }
}

int PlanManager::IsPlanMadeAtObject(const Plan *plan, int objectKind)
{
    if (plan == 0)
        return 0;
    return plan->IsMadeAtObject(objectKind);
}

void PlanManager::ToggleAllPlansInUI()
{
    cheatShowAllPlans ^= 1;
}

void PlanManager::ToggleIgnoreRequirements()
{
    cheatIgnoreRequirements ^= 1;
}

int PlanManager::IgnoringRequirements()
{
    return cheatIgnoreRequirements;
}

void PlanManager::ForceAllPlansToUnlock()
{
    for (PlanList::iterator i = mLocked.begin(); i != mLocked.end();) {
        s16 id = (*i)->mID;
        i++;
        UnlockPlan(id, false, false);
    }
}

// Buying or placing an object counts as making its plan, for the goals.
void PlanManager::ObjectPlanPlaced(int guid)
{
    ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(guid);
    if (selector == 0)
        return;
    s16 type = selector->GetDefinition()[9];
    if (type == 14 || type == 8 || type == 5)
        return;
    const Plan *plan = GetPlanByGUID(guid);
    if (plan)
        GetNeighborhood()->GetGoalAndUnlockData()->PlanMade(plan->mID);
}

// NON_MATCHING: 119 of 127 words are the game's at 0x1B3138; the other 8 are two saved registers the
// other way round (the balloon list's address in s4 and the unused list's in s1). Tried: the last two
// fields in the list of initialisers, the unused list named there, the balloon list copied from a
// temporary, and LoadPlans in a do-while.
#ifdef NON_MATCHING
PlanManager::PlanManager() : mBalloons(eastl::allocator()), mBalloonTime(0), mBalloon(0)
{
    field_0x5e50 = 0;
    field_0x5e54 = 0;
    LoadPlans();
}
#endif
