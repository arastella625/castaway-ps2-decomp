#ifndef GAME_INTERACTOR_INTERACTORINPUTMANAGER_H
#define GAME_INTERACTOR_INTERACTORINPUTMANAGER_H

namespace InteractorModule {

// Wii: InteractorInputManager. Only the command enum the interactors take is declared.
class InteractorInputManager {
public:
    // Wii: InteractorCommand. 7 and 8 are the two analogue axes (Interactor::OnCommandUpdate).
    enum InteractorCommand {
        COMMAND_AXIS_0 = 7,
        COMMAND_AXIS_1 = 8
    };
};

}

#endif
