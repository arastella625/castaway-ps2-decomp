#include "game/simulator/core2/cXPerson.h"

void cXPerson::RemoveAllFromRoutingQueue(cXPerson *person)
{
    if (!person)
        return;
    while (s_RoutingQueue.Contains(person))
        s_RoutingQueue.Remove(person);
}

void cXPerson::RemoveAllFromTrappedQueue(cXPerson *person)
{
    if (!person)
        return;
    while (s_TrappedQueue.Contains(person))
        s_TrappedQueue.Remove(person);
}
