#include "game/simulator/core/Lot.h"
#include "game/simulator/core/LotToLotTransition.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "common/EGlobal.h"

// The portal object, whose semi-global tables hold the ways between lots.
const int kPortalGUID = 0xf85f;

// Fills the table the first time it's needed. Each block reads one constant table of
// portal_sg, whose value n is about way n.
void LotToLotTransition::Initialize()
{
    if (m_Initialized)
        return;
    m_Initialized = true;

    ObjectFolder *folder = GetObjectFolder();
    ObjSelector *portal = folder->GetSelectorByGUID(kPortalGUID);
    NamespaceSelector *names = folder->GetNamespaceSelector(portal->GetSemiNamespaceID());

#define READ_TABLE(id, statement)                                                              \
    {                                                                                          \
        ObjectDataBehaviorConstants *table = names->GetBehaviorConstants(id);                  \
        ConsoleAutoRefCount<ObjectDataBehaviorConstants> constants(table);                     \
        if (table)                                                                             \
            table->AddRef();                                                                   \
        for (u8 i = 1; i < constants->CountValues(); i++) {                                    \
            Transition &way = m_Transitions[i - 1];                                            \
            statement;                                                                         \
        }                                                                                      \
    }

    READ_TABLE(0x2000, way.mID = i;
               way.mFromLot = constants->GetValue(i))
    READ_TABLE(0x2001, way.mToLot = constants->GetValue(i))
    READ_TABLE(0x2002, way.mHours = constants->GetValue(i))
    READ_TABLE(0x2003, way.mHygiene = constants->GetValue(i))
    READ_TABLE(0x2004, way.mEnergy = constants->GetValue(i))
    READ_TABLE(0x2006, way.field_0x6 = constants->GetValue(i))
    READ_TABLE(0x2007, way.field_0x8 = constants->GetValue(i))
    READ_TABLE(0x2008, way.mMinBody = constants->GetValue(i))
    READ_TABLE(0x2009, way.mBodyDiscount = constants->GetValue(i))
#undef READ_TABLE

    // A loop whose body the release build dropped. Wii has none of it.
    for (int i = 0; i < kNumTransitions; i++) {
    }
}

#define ABS(value) ((value) >= 0 ? (value) : -(value))

// How far a lot's number is from the end of the trip, 0 for a lot between the two ends. Wii
// has it inlined; the name is ours.
static inline int Detour(u8 from, u8 to, u8 lot)
{
    if ((from < lot && lot < to) || (to < lot && lot < from))
        return 0;
    return ABS(to - lot);
}

// Which ways are open, for a Sim on the lot other than the player's. BuildTransitionList
// doesn't read the answer: it asks LotManager whether the way has been used.
void LotToLotTransition::UpdateAvailability(Neighbor *neighbor)
{
    bool update = neighbor && neighbor->mPerson
        && neighbor->mPerson != _globals.mPlayerPerson;
    if (update) {
        for (int i = 0; i < kNumTransitions; i++) {
            Transition &way = m_Transitions[i];
            way.mAvailable = LotManager::Instance()->IsTransitionOpen(way.mID, true);
        }
    }
}

// Not matching: 50 of 403 words differ (the game has 404). The loop that turns the path round
// counts up in the game and down here (0x1FE0A4 to 0x1FE0D8), and Detour's test keeps its
// answer in another register and reads the lot's number a second time (0x1FE208 to 0x1FE2AC).
// Tried for the loop: an unsigned counter (it counts up, with sltu for the game's slt), a
// separate last index, references, pointers, a while loop, the counter declared outside and
// an inline function. For the test: in place, if and else, its parameter as a node, and the
// plus 1 inside it.
#ifdef NON_MATCHING
// Finds the cheapest way from one lot to another by the ways somebody has already used, and
// adds up what it costs. It is a best-first search: the open list holds the lots reached and
// not yet left, and each turn leaves the one with the lowest cost.
bool LotToLotTransition::BuildTransitionList(u8 from, u8 to, s16 id, s16 &energy, float &hours,
    s16 *hygiene, u8 *path)
{
    Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(id);
    if (neighbor == 0)
        return false;

    energy = 0;
    *hygiene = 0;
    hours = 0.0f;
    int body = neighbor->mPersonData[0x10];
    Initialize();
    UpdateAvailability(neighbor);
    if (path)
        path[0] = 0;

    LotNode nodes[kNumLots];
    LotNodeList open;
    for (u8 i = 0; i < kNumLots; i++) {
        LotNode &node = nodes[i];
        node.mNumWays = 0;
        node.mLot = i + 1;
        node.mWay = 0;
        node.mFrom = 0;
        node.mCost = 0;
        node.mEnergy = 0;
        if ((u8)(i + 1) == from) {
            node.mState = LotNode::kOpen;
            open.push_front(node);
        } else
            node.mState = LotNode::kNotReached;
    }
    for (u8 way = 0; way < kNumTransitions; way++) {
        LotNode *node = FindLotNode(nodes, m_Transitions[way].mFromLot);
        node->mWays[node->mNumWays++] = way;
    }

    while (!open.empty()) {
        LotNode *best = 0;
        for (LotNodeList::iterator it = open.begin(), end = open.end(); it != end; ++it) {
            if (best == 0)
                best = &*it;
            else {
                LotNode &node = *it;
                if (node.mCost < best->mCost)
                    best = &node;
            }
        }
        if (best == 0)
            return false;

        if (best->mLot == to) {
            int count = 0;
            LotNode *node = best;
            while (node->mWay) {
                Transition *transition = FindTransition(m_Transitions, node->mWay);
                if (path)
                    path[count++] = node->mWay;
                energy += node->mEnergy;
                *hygiene += transition->mHygiene;
                if (transition->mHours)
                    hours += (float)transition->mHours;
                else
                    hours += 0.25f;
                node = FindLotNode(nodes, node->mFrom);
            }
            if (path) {
                path[count] = 0;
                for (int i = 0; i < count / 2; i++) {
                    u8 other = path[i];
                    path[i] = path[count - 1 - i];
                    path[count - 1 - i] = other;
                }
            }
            return true;
        }

        LotNodeList::remove(*best);
        best->mState = LotNode::kDone;
        for (u8 i = 0; i < best->mNumWays; i++) {
            Transition *transition = &m_Transitions[best->mWays[i]];
            if (transition->mFromLot == best->mLot && transition->IsAvailable()) {
                LotNode *next = FindLotNode(nodes, transition->mToLot);
                if (next->mState != LotNode::kDone) {
                    int cost = Detour(from, to, next->mLot);
                    s16 wayEnergy;
                    if (body >= transition->mMinBody)
                        wayEnergy = transition->mEnergy - transition->mBodyDiscount;
                    else
                        wayEnergy = transition->mEnergy;
                    cost = best->mCost + (cost + 1);
                    cost += (int)((float)wayEnergy + (float)transition->mHours * 0.3f);
                    if (next->mState == LotNode::kOpen) {
                        if (cost < next->mCost) {
                            next->mCost = cost;
                            next->mEnergy = wayEnergy;
                            next->mWay = transition->mID;
                            next->mFrom = best->mLot;
                        }
                    } else {
                        next->mCost = cost;
                        next->mEnergy = wayEnergy;
                        next->mWay = transition->mID;
                        next->mFrom = best->mLot;
                        next->mState = LotNode::kOpen;
                        open.push_front(*next);
                    }
                }
            }
        }
    }
    return false;
}
#endif

// The lot a way leads to, 0 for a number that is no way.
u8 LotToLotTransition::GetTransitionEnd(s16 way)
{
    Initialize();
    Transition *transition = FindTransition(m_Transitions, way);
    if (transition)
        return transition->mToLot;
    return 0;
}

// What one way costs a Sim. Enough body skill takes the discount off the energy.
void LotToLotTransition::GetTransitionCost(s8 way, s16 simID, s16 &energy, float &hours,
    s16 &hygiene)
{
    Initialize();
    energy = 0;
    hours = 0.0f;
    hygiene = 0;
    Transition *transition = FindTransition(m_Transitions, way);
    if (transition) {
        Neighbor *neighbor = GetNeighborhood()->FindNeighborByID(simID);
        if (neighbor) {
            if (neighbor->mPersonData[0x10] >= transition->mMinBody)
                energy = transition->mEnergy - transition->mBodyDiscount;
            else
                energy = transition->mEnergy;
            hours = (float)transition->mHours;
            hygiene = transition->mHygiene;
        }
    }
}
