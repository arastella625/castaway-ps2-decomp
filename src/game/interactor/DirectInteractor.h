#ifndef GAME_INTERACTOR_DIRECTINTERACTOR_H
#define GAME_INTERACTOR_DIRECTINTERACTOR_H

#pragma interface

#include "game/interactor/Interactor.h"

class PlumbBob;

namespace InteractorModule {

// Wii: DirectInteractor, the interactor that drives the player's Sim directly. PS2 vtable
// 0x4B1528 (its slots pair with the Wii's __vt__Q216InteractorModule16DirectInteractor).
// game/simulator/core/cXObjectPrims.cpp and core2/cXPerson.cpp have their own views of it.
class DirectInteractor : public Interactor {
public:
    u32 pad_0x6c[6];
    PlumbBob *mPlumbBob;      // 0x84  OnStop stores PlumbBob::GetPlumbob()
    u32 pad_0x88;
    int mAutonomous;          // 0x8c  Wii byte +0x81, IsAutonomous; SetAutonomous sets it
    u32 pad_0x90[0xf];
    int mInObjectMenu;        // 0xcc  Wii byte +0xB5; StopInObjectMenu and ChooseAction clear it

    virtual ~DirectInteractor();
    virtual void OnCreate();
    virtual void OnDestroy();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnStop();
    virtual void Update(float seconds);
    virtual void GetInteractorInfo(InteractorInfo &info);
    virtual void UpdateObjectHighlights(EIObjectMan *man);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandReleased(InteractorInputManager::InteractorCommand command);
    virtual void OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
    virtual void ResetInputState();
    virtual void ResetIdleTime();
    virtual float GetSelectionRadius();
    virtual void ExecuteObjectActionMenu(cXObject *object);
    virtual void StopInObjectMenu();
    virtual int ChooseAction(Interaction *action);
    virtual void PreDraw(InteractorVisualizer &visualizer);
    virtual void Draw(InteractorVisualizer &visualizer);

    void SetAutonomous();
    // Wii's name. Declared for ActionMenu::CloseMenu.
    void ClearUsingEdithMenu(); // 0x176698
};

}

#endif
