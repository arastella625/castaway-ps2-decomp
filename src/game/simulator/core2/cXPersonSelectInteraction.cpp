#include "game/simulator/core2/cXPerson.h"

#include "common/eastl.h"
#include "game/simulator/utility/Random.h"

extern int checkTreeCount;           // 0x49234C  Wii's name
extern f32 gMinAutonomySittingScore; // 0x492318  Wii's name

// The best score first.
inline bool operator<(const ScoredInteraction &a, const ScoredInteraction &b)
{
    if (a.mScore > b.mScore)
        return true;
    return false;
}

typedef eastl::list<ScoredInteraction, eastl::allocator> ScoreList;

// EASTL's merge and sort, out of line in the game.
template <> void ScoreList::sort();

template <> void ScoreList::merge(ScoreList &other)
{
    if (this != &other) {
        iterator first(begin());
        iterator firstX(other.begin());
        iterator last(end());
        iterator lastX(other.end());
        while (first != last && firstX != lastX) {
            if (*firstX < *first) {
                iterator next(firstX);
                splice(first, other, firstX, ++next);
                firstX = next;
            } else
                ++first;
        }
        if (firstX != lastX)
            splice(last, other, firstX, lastX);
    }
}

template <> void ScoreList::sort()
{
    if (mNode.mpNext != &mNode && mNode.mpNext != mNode.mpPrev) {
        ScoreList left(eastl::allocator(0));
        ScoreList right(eastl::allocator(0));
        iterator middle(begin());
        iterator tail(end());
        while (middle != tail && ++middle != tail)
            --tail;
        left.splice(left.begin(), *this, begin(), middle);
        right.splice(right.begin(), *this);
        left.sort();
        right.sort();
        splice(begin(), left);
        merge(right);
    }
}

typedef eastl::map<s16, bool, eastl::less<s16>, eastl::allocator> ResultMap;
typedef ResultMap::iterator ResultIterator;
template <> ResultIterator::rbtree_iterator(const ResultIterator::node_type *node);
template <> ResultIterator::rbtree_iterator(const ResultIterator &other);
template <> ResultMap::value_type &ResultIterator::operator*() const;
template <> ResultIterator ResultMap::base_type::find(const s16 &key);
template <> ResultIterator ResultMap::base_type::lower_bound(const s16 &key);
template <> ResultIterator ResultMap::base_type::insert(ResultIterator position, const ResultMap::value_type &value);
template <> void ResultMap::base_type::DoNukeSubtree(ResultMap::node_type *node);

// Wii's name. Picks at random among the best scores (CalcInteractionRandCount says how many), or takes the
// first when it is an auto first select, and runs the check trees that weren't run for the score. What fails
// leaves the list and it picks again. `again` asks for another tick once ten check trees ran in this one.
ScoredInteraction *cXPerson::SelectInteraction(ScoredList &scored, bool &again)
{
    again = false;
    int count = scored.size();
    if (count > 0) {
        scored.sort();
        ResultMap results(eastl::allocator(0));
        int range = CalcInteractionRandCount();
        ScoredList::iterator it;
        if (sDumpTFBA) {
            it = scored.begin();
            int limit = sDumpTFBACount;
            if (limit == 0xff)
                limit = 1000;
            for (int i = 0; i < limit && it != scored.end(); i++) {
                *it;
                it++;
            }
        }
        int left = count;
        bool good;
        do {
            if ((f32)checkTreeCount >= 10.0f) {
                again = true;
                return 0;
            }
            good = true;
            it = scored.begin();
            int skip;
            if ((*it).mFlags.testFlag(1))
                skip = 0;
            else if (range > left)
                skip = SRand(left);
            else
                skip = SRand(range);
            for (int i = 0; i < skip; i++)
                it++;
            ScoredInteraction &chosen = *it;
            cXObject *object = GetObjectFromID(chosen.mObjectID);
            if (!object)
                good = false;
            else if (((u32 *)object->GetDef())[7] != chosen.mGUID)
                good = false;
            s16 params[4] = { 1, 0, 0, 0 };
            if (good) {
                if (chosen.mFlags.testFlag(0))
                    params[1] = 1;
                if (chosen.mPrefixCheckTreeID != 0 && !chosen.mFlags.testFlag(3)) {
                    ResultIterator found(results.find(chosen.mObjectID));
                    if (found != results.end())
                        good = (*found).second;
                    else {
                        checkTreeCount++;
                        good = RunCheckTree(chosen.mBehavior, chosen.mObjectID, chosen.mPrefixCheckTreeID, 0);
                        results[chosen.mObjectID] = good;
                    }
                }
            }
            if (good) {
                bool passed = true;
                if (!chosen.mFlags.testFlag(2)) {
                    checkTreeCount++;
                    passed = RunCheckTree(chosen.mBehavior, chosen.mObjectID, chosen.mCheckTreeID, params);
                }
                if (passed) {
                    if (!IsIdling() && chosen.mScore < gMinAutonomySittingScore)
                        good = false;
                } else
                    good = false;
            }
            if (!good) {
                scored.erase(it);
                left--;
            }
        } while (!good && left > 0);
        if (sDumpTFBA) {
            if (good) {
                const ScoredInteraction &shown = *it; // Wii: read here too, for a report that isn't in the game
            }
        }
        if (good)
            return &*it;
    }
    return 0;
}
