#include "game/cas/CasEvents.h"

// The game compiled these two beside CasEvent's destructor and inlined it: their destructors
// end with CasEvent's vtable store and the delete.
inline CasEvent::~CasEvent()
{
}

CasEventInitCharacter::~CasEventInitCharacter()
{
}

void CasEventInitCharacter::Log() const
{
}

CasEventResetCharacterDraw::~CasEventResetCharacterDraw()
{
}

void CasEventResetCharacterDraw::Log() const
{
}
