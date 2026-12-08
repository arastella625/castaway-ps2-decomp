#include "game/statemachine/InLevelCreateASimState.h"
#include "game/UIDB.h"

// Wii calls CreateASimBaseState::Reset; PS2 inlines it.
void InLevelCreateASimState::Reset()
{
    _globals.TraceStallTimer("InLevelCreateASimState::Reset 1");
    ResetInline();
    _globals.TraceStallTimer("InLevelCreateASimState::Reset 2");
    _gd.PrepareSimData(UIDB::UIDBGetInt("CAS_neighborID"), 0);
    _globals.TraceStallTimer("InLevelCreateASimState::Reset 3");
}
