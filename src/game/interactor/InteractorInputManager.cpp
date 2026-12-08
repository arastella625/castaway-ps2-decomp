#include "game/interactor/InteractorInputManager.h"

// Wii: CloseSession(int). The other interactors inline it; this is the copy they don't use.
void InteractorModule::InteractorInputManager::CloseSessionOutOfLine(int player)
{
    (player + mInstances.begin())->CloseSession();
}
