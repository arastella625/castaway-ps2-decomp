// The game calls the test's constructor and destructor here; FlashPiMenu.cpp has no other use of it.
#define OBJTESTSIM_DECLARE_ONLY
#include "game/simulator/core2/InteractionList.h"
#include "game/simulator/core2/ObjTestSim.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/interactor/FlashPiMenu.h"
#include "common/EGlobal.h"

extern const int MAX_INTERACTIONS; // 0x4D96F0  Wii's name

// The "go here" menu, on the invisible object made for it. With a, the first interaction starts at
// once and no menu opens. True even when the object has none.
bool FlashPiMenu::CreateMenuForGoHere(bool a)
{
    if (!_globals.mPlayerPerson)
        return false;
    CreateGoHereObjectForMenu();
    if (mGoHereObject) {
        InteractionList list;
        ObjTestSim test(_globals.mPlayerPerson, mGoHereObject);
        test.AppendInteractionsForMenu(list, MAX_INTERACTIONS, true);
        if (list.size()) {
            if (a) {
                ChooseAction(mGoHereObject, list.begin(), false);
                CleanupGoHereObject();
                return false;
            }
            CreateInteractionMenu(mGoHereObject, list);
        }
        return true;
    }
    return false;
}
