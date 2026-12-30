// The functions of Interaction that the game's callers reach out of line. The destructor is
// inline in the header for everyone else.
#define INTERACTION_DECLARE_ONLY
#include "game/simulator/core/Interaction.h"

Interaction::~Interaction()
{
    if (mExtra)
        delete[] mExtra;
}

void Interaction::SetStackVars(s16 *vars)
{
    field_0x18[0] = vars[0];
    field_0x18[1] = vars[1];
    field_0x18[2] = vars[2];
    field_0x18[3] = vars[3];
}

// SetIconObject's out-of-line copy.
void Interaction::SetIconObjectOutOfLine(cXObject *object)
{
    mIconObject = object;
}
