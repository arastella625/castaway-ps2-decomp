#include "game/interactor/FlashPiMenu.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core/ObjectModule.h"
#include "engine/graphics/ERShader.h"
#include "game/interactor/CreateObject.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/cXObject.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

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

static inline UISimulatorSupport::ObjectResData *GetResData(cXObject *object)
{
    return *(UISimulatorSupport::ObjectResData **)&object->GetDef()[0x60];
}

// The icon for an object in the menu: the catalog's, or a Sim's thumbnail, whose shader it hands
// back too.
u32 GetShaderForObject(cXObject *object, ERShader **shader)
{
    if (shader)
        *shader = 0;
    u32 icon = 0;
    if (!object)
        return 0;
    if (object->GetGUID() == 0x7c4) {
        icon = 0xFE47C11A;
    } else if (object->GetSelector()->GetIsPerson()) {
        if (shader) {
            object->GetSelector()->GetThumbnail(shader);
            if (*shader)
                icon = (*shader)->GetResId();
        }
    } else if (object->IsMultiTile()) {
        cXMTObject *part = object->GetMTObject();
        part = part->mFirstPart ? part->mFirstPart : part;
        while (part) {
            if (GetResData(part)) {
                icon = GetResData(part)->mIconShader;
                break;
            }
            part = part->GetNextMultiTileObject();
        }
    } else if (GetResData(object)) {
        icon = GetResData(object)->mIconShader;
    }
    return icon;
}

void FlashPiMenu::DirectControlData::InitOutOfLine()
{
    Init();
}
