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
