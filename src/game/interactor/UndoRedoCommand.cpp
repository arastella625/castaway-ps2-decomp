#include "game/interactor/Interactor.h"

InteractorModule::UndoRedoCommand::UndoRedoCommand()
{
    Erase();
}

void InteractorModule::UndoRedoCommand::Erase()
{
    memset(this, 0, sizeof(UndoRedoCommand));
}
