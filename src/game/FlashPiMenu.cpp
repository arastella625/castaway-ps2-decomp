#include "game/interactor/FlashPiMenu.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"

using namespace InteractorModule;

// The three hand the object direct control points at to player 0's interactor.
void FlashPiMenu::SwitchToNextObject()
{
    InteractorManager *manager = InteractorManager::GetSingleton();
    if (manager->IsInitialized()) {
        DirectInteractor *interactor = (DirectInteractor *)manager->GetPlayerInteractor(0, 0);
        if (interactor)
            interactor->SetAdvanceRightISim((cXObject *)mDirectControl.field_0x0);
    }
}

void FlashPiMenu::SwitchToPreviousObject()
{
    InteractorManager *manager = InteractorManager::GetSingleton();
    if (manager->IsInitialized()) {
        DirectInteractor *interactor = (DirectInteractor *)manager->GetPlayerInteractor(0, 0);
        if (interactor)
            interactor->SetAdvanceLeftISim((cXObject *)mDirectControl.field_0x0);
    }
}

void FlashPiMenu::SwitchToExpandedMenu()
{
    InteractorManager *manager = InteractorManager::GetSingleton();
    if (manager->IsInitialized()) {
        DirectInteractor *interactor = (DirectInteractor *)manager->GetPlayerInteractor(0, 0);
        if (interactor)
            interactor->SetExpandedMenuISim((cXObject *)mDirectControl.field_0x0);
    }
}

// The go-here object is killed only if it is still in the object list.
void FlashPiMenu::CleanupGoHereObject()
{
    if (mGoHereObject) {
        bool found = false;
        cXObject *object = GetObjectModule()->GetFirst();
        do {
            if (object == mGoHereObject)
                found = true;
            object = object->GetNext();
        } while (object && !found);
        if (found) {
            s16 id = mGoHereObject->GetID();
            mGoHereObject = 0;
            GetObjectModule()->KillObject(id);
        }
    }
}
