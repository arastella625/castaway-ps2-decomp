#include "game/interactor/InteractorInputManager.h"

// Wii: CloseSession(int). The other interactors inline it; this is the copy they don't use.
void InteractorModule::InteractorInputManager::CloseSessionOutOfLine(int player)
{
    (player + mInstances)->CloseSession();
}

bool InteractorModule::InteractorInputManager::OpenSession(int player, Interactor *interactor, int buttonCount,
                                                           const ButtonSemantic *buttons, int stickCount,
                                                           const StickSemantic *sticks, const char *name,
                                                           int priority)
{
    return OpenSessionInline(player, interactor, buttonCount, buttons, stickCount, sticks, name, priority);
}

void InteractorModule::InteractorInputManager::InstanceData::CloseSessionOutOfLine()
{
    CloseSession();
}
