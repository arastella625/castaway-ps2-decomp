#include "game/cas/CasListener.h"

// Each category goes to its handler; the cases are in the order of the handlers' slots, which
// is the order of the game's blocks.
void CasListener::HandleEvent(const CasEvent &event)
{
    switch (event.GetCategory()) {
    case 2:
        HandleEventChangeFocus((const CasEventChangeFocus &)event);
        break;
    case 4:
        HandleEventChangeCharacter((const CasEventChangeCharacter &)event);
        break;
    case 0:
        HandleEventInitCharacter((const CasEventInitCharacter &)event);
        break;
    case 1:
        HandleEventResetCharacter((const CasEventResetCharacter &)event);
        break;
    case 3:
        HandleEventStoreCharacter((const CasEventStoreCharacter &)event);
        break;
    case 5:
        HandleEventMorphCharacter((const CasEventMorphCharacter &)event);
        break;
    case 6:
        HandleEventResetCharacterDraw((const CasEventResetCharacterDraw &)event);
        break;
    case 7:
        HandleEventSetMorphRegion((const CasEventSetMorphRegion &)event);
        break;
    }
}

CasListener::~CasListener()
{
}

void CasListener::SetMediator(CasMediator *mediator)
{
    mMediator = mediator;
}

void CasListener::HandleEventChangeFocus(const CasEventChangeFocus &event)
{
}

void CasListener::HandleEventChangeCharacter(const CasEventChangeCharacter &event)
{
}

void CasListener::HandleEventInitCharacter(const CasEventInitCharacter &event)
{
}

void CasListener::HandleEventResetCharacter(const CasEventResetCharacter &event)
{
}

void CasListener::HandleEventStoreCharacter(const CasEventStoreCharacter &event)
{
}

void CasListener::HandleEventMorphCharacter(const CasEventMorphCharacter &event)
{
}

void CasListener::HandleEventResetCharacterDraw(const CasEventResetCharacterDraw &event)
{
}

void CasListener::HandleEventSetMorphRegion(const CasEventSetMorphRegion &event)
{
}
