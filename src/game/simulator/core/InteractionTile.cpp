#include "game/simulator/core/CTilePt.h"
#include "game/simulator/core/Interaction.h"

// BUG: the tile is only worked out the first time. Every later call, for any interaction, gets the
// tile of the first one's object.
const CTilePt &Interaction::GetCTilePt() const
{
    static CTilePt stat = mStackObject->GetCTilePt();
    return stat;
}
