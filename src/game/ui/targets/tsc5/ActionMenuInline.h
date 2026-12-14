#ifndef GAME_UI_TARGETS_TSC5_ACTIONMENUINLINE_H
#define GAME_UI_TARGETS_TSC5_ACTIONMENUINLINE_H

#include "game/ui/targets/tsc5/ActionMenu.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/DirectInteractor.h"

// Wii's body of ActionMenu::CloseMenu: the menu ends now if it is up, or is marked to close
// when it comes up; then the player's interactor leaves its menu mode.
inline void ActionMenu::CloseMenuInline(bool a)
{
    if (mShown || field_0x16c) {
        if (field_0x164)
            TerminateMenu(a);
        else
            mCloseRequested = 1;
        InteractorModule::InteractorManager *manager =
            InteractorModule::InteractorManager::GetSingleton();
        if (manager->IsInitialized()) {
            InteractorModule::DirectInteractor *interactor =
                (InteractorModule::DirectInteractor *)manager->GetPlayerInteractor(0, 0);
            if (interactor)
                interactor->ClearUsingEdithMenu();
        }
    }
}

#endif
