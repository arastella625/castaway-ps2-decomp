#include "game/ui/targets/cas/CasEventStoreCharacter.h"

// The game compiled this file beside CasEvent's destructor and inlined it: its destructor
// ends with CasEvent's vtable store and the delete.
inline CasEvent::~CasEvent()
{
}

CasEventStoreCharacter::~CasEventStoreCharacter()
{
}

void CasEventStoreCharacter::Log() const
{
}
