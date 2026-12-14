#include "game/statemachine/PreGameCreateAFamilyState.h"

// Wii calls CreateASimBaseState::Reset; PS2 inlines it.
void PreGameCreateAFamilyState::Reset()
{
    ResetInline();
    _gd.PrepCreateAFamilyData(_globals.field_0x470);
}
