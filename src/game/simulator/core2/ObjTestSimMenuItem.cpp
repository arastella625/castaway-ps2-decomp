// The game calls Interaction's destructor here.
#define INTERACTION_DECLARE_ONLY
#include "game/simulator/core2/ObjTestSim.h"

#include "game/simulator/core/Interaction.h"
#include "game/simulator/core2/InteractionList.h"
#include "game/simulator/core2/StackElem.h"

// A copy of the interaction with its own text, colour and stack variables, from the primitive a
// check tree calls.
void ObjTestSim::MakeNewMenuItem(const u16 *text, const s16 *vars, StackElem *elem, s16 color)
{
    if (IsMenuInProgressInline()) {
        Interaction item(*sInteraction);
        item.SetHidden(color == 1);
        item.SetDisabled(color == 2);
        item.mName = text;
        item.field_0x18[0] = vars[0];
        item.field_0x18[1] = vars[1];
        item.field_0x18[2] = vars[2];
        item.field_0x18[3] = vars[3];
        item.SetFlag(4, true);
        if (elem->mNumLocals)
            item.SetLocalVars(elem->GetLocals(), elem->mNumLocals);
        sMenu->push_back(item);
    }
}
