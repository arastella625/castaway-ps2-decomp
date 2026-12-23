#include "game/simulator/core2/InteractionList.h"

InteractionList::InteractionList()
{
    mHead = 0;
    mTail = 0;
}

InteractionList::~InteractionList()
{
    clear();
}

int InteractionList::size() const
{
    int count = 0;
    for (Interaction *action = mHead; action; action = Next(action))
        count++;
    return count;
}

void InteractionList::push_back(const Interaction &action)
{
    push_back(new Interaction(action));
}

void InteractionList::push_back(cXPerson *person, cXObject *object, int index, int priority)
{
    push_back(new Interaction(person, object, index, priority));
}

void InteractionList::push_back(cXPerson *person, cXPerson *other)
{
    push_back(new Interaction(person, other));
}

void InteractionList::clear()
{
    Interaction *next = mHead;
    while (next) {
        Interaction *action = next;
        next = Next(next);
        delete action;
    }
    mTail = 0;
    mHead = 0;
}

#ifdef NON_MATCHING
// 62 of 65 words line up: the second test of the loop reads the position again in the game, and
// here from a register that keeps it from the first. With `previous` made before the first if
// the loop is right, and three words of that if differ instead. Tried: the walk as while, for and
// with a break, `previous` as a pointer and as an iterator, the two sides of each comparison
// swapped, in a local and in a helper, and an else for the second half.
// As two arguments the position is read first, the way the game does it.
static inline bool IsSame(Interaction *a, Interaction *b) { return a == b; }

// Takes one interaction out of the list and deletes it.
void InteractionList::remove(const iterator &position)
{
    if (IsSame(mHead, position)) {
        Interaction *next = Next(position);
        delete (Interaction *)position;
        mHead = next;
        if (mTail == position)
            mTail = 0;
        return;
    }
    iterator previous(mHead);
    while (previous) {
        if (IsSame(Next(previous), position))
            break;
        previous = iterator(Next(previous));
    }
    if (previous) {
        Interaction *next = Next(previous);
        Interaction *action = next;
        if (next)
            next = Next(next);
        delete action;
        previous.mAction->field_0x4 = (u32)next;
        if (mTail == position)
            mTail = previous;
    }
}
#endif
