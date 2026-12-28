#include "game/interactor/FlashPiMenu.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXObject.h"

#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/ISimInstance.h"
#include "game/simulator/core/Interaction.h"
#include "game/ui/core/UIAUDIO.h"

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

#ifdef NON_MATCHING
// 9 of 49 words differ; one shape tried.
// Puts what the player's Sim can do with every object in the list in the menu. A list of one
// gets its menu at once; for more, "go here" is asked first.
bool FlashPiMenu::CreateObjectMenuFromObjList(TNodeList<IBaseSimInstance *> &objects)
{
    if (!_globals.mPlayerPerson)
        return false;
    bool empty = objects.IsEmpty();
    bool single = false;
    if (objects.Head() == objects.Tail() && !objects.IsEmpty())
        single = true;
    for (NLIteratorPtrType *node = objects.Head(); node; node = node->mNext) {
        cXObject *object = ((ISimInstance *)TNodeList<IBaseSimInstance *>::GetValue(node))->mObject;
        if (object)
            AddObjectInteractionsToMenu(object, single, false);
    }
    if (!single && !CreateMenuForGoHere(empty))
        return false;
    _gd.mHudTarget->ShowMenu(false);
    return true;
}
#endif

#ifdef NON_MATCHING
// 38 of 49 words differ by position; one shape tried.
void FlashPiMenu::DirectControlCreateObjectMenuFromObjList(TNodeList<IBaseSimInstance *> &objects,
                                                           bool a, bool b, bool c)
{
    if (!_globals.mPlayerPerson || objects.IsEmpty())
        return;
    mDirectControl.field_0xc = 1;
    NLIteratorPtrType *node = objects.Head();
    bool single = objects.Head() == objects.Tail();
    if (single || !mDirectControl.field_0x0 || !mDirectControl.field_0x8) {
        cXObject *object = ((ISimInstance *)TNodeList<IBaseSimInstance *>::GetValue(node))->mObject;
        if (object) {
            if (!a && !b)
                mDirectControl.field_0x8 = 1;
            else
                mDirectControl.field_0x8 = 0;
            mDirectControl.field_0x0 = (int)object;
            mDirectControl.field_0x4 = a;
            AddObjectInteractionsToMenu(object, single, a);
        }
    }
    _gd.mHudTarget->ShowMenu(c);
}
#endif

void FlashPiMenu::BackedOutOfMenu()
{
    mDirectControl.Init();
    Interactor *interactor = InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    if (interactor)
        interactor->ChooseAction(0);
}

#ifdef NON_MATCHING
// 1 of 115 words differs, at the choice of sound. Two shapes tried.
// Hands the picked action to the player's interactor, if its Sim and its object still exist.
bool FlashPiMenu::ChooseAction(cXObject *object, Interaction *action, bool close)
{
    mDirectControl.Init();
    if (!object) {
        field_0x4 = 1;
        Die();
        return true;
    }
    if (!action)
        return false;
    ObjectModule *module = GetObjectModule();
    if (!module)
        return false;
    cXObject *target = action->GetStackObjectOutOfLine();
    cXObject *person = (cXObject *)action->GetPerson();
    bool foundTarget = false;
    bool foundPerson = false;
    for (cXObject *other = module->GetFirst(); other; other = other->GetNext()) {
        if (person == target && other == target) {
            foundTarget = true;
            foundPerson = true;
        } else if (other == target) {
            foundTarget = true;
        } else if (other == person) {
            foundPerson = true;
        }
        if (foundPerson && foundTarget)
            break;
    }
    bool chosen;
    if (foundPerson && foundTarget) {
        Interactor *interactor = InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
        if (!interactor)
            chosen = false;
        else
            chosen = interactor->ChooseAction(action);
    } else {
        chosen = false;
    }
    UIAUDIO::Instance()->PlaySound(chosen ? 0x374BDCEA : 0x6E2778B7);
    if (chosen && mGoHereObject == object)
        mGoHereObject = 0;
    if (close) {
        field_0x4 = 1;
        Die();
    }
    return chosen;
}
#endif
