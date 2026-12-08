#ifndef GAME_INTERACTOR_SOCIALMODEINTERACTOR_H
#define GAME_INTERACTOR_SOCIALMODEINTERACTOR_H

#pragma interface

#include "game/interactor/Interactor.h"

namespace InteractorModule {

// Wii: SocialModeInteractor, the cursor while a social interaction menu is up. PS2 vtable
// 0x4B0C58.
class SocialModeInteractor : public Interactor {
public:
    s16 mInteractionIndex;  // 0x6c  ChooseAction: the chosen interaction's tree-table index, -2 for none
    int mFilter0;           // 0x70  OnStart adds two controller filters
    int mFilter1;           // 0x74

    virtual ~SocialModeInteractor();
    virtual void OnCreate();
    virtual void OnDestroy();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnStop();
    virtual void Update(float seconds);
    virtual void GetInteractorInfo(InteractorInfo &a);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandReleased(InteractorInputManager::InteractorCommand command);
    virtual void OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value);
    virtual void ResetInputState();
    virtual float GetSelectionRadius();
    virtual int ChooseAction(Interaction *a);
    virtual void PreDraw(InteractorVisualizer &a);
    virtual void Draw(InteractorVisualizer &a);

    void ResetChosenAction(); // 0x17AF28
};

}

#endif
