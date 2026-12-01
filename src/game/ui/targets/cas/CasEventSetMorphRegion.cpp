#include "game/ui/targets/cas/CasEventSetMorphRegion.h"

// The game compiled this file beside CasEvent's destructor and inlined it: its destructor
// ends with CasEvent's vtable store and the delete.
inline CasEvent::~CasEvent()
{
}

CasEventSetMorphRegion::~CasEventSetMorphRegion()
{
}

void CasEventSetMorphRegion::Log() const
{
}
