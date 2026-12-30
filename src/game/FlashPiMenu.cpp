#include "game/interactor/FlashPiMenu.h"
#include "game/interactor/DirectInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/RayInteractor.h"
#include "game/simulator/core/ObjectModule.h"
#include "engine/graphics/ERShader.h"
#include "game/interactor/CreateObject.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/cXObject.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/core2/InteractionList.h"
#include "game/simulator/utility/BString2.h"
#include "engine/graphics/ERShader.h"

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
inline void FlashPiMenu::CleanupGoHereObjectInline()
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

void FlashPiMenu::CleanupGoHereObject()
{
    CleanupGoHereObjectInline();
}

// Puts what the player's Sim can do with every object in the list in the menu. A list of one
// gets its menu at once; for more, "go here" is asked first.
int FlashPiMenu::CreateObjectMenuFromObjList(TNodeList<ISimInstance *> &objects)
{
    if (!_globals.mPlayerPerson)
        return false;
    bool empty = objects.IsEmpty();
    bool single = objects.Head() == objects.Tail() && !empty;
    for (NLIteratorPtrType *node = objects.Head(); node; node = node->mNext) {
        cXObject *object = ((ISimInstance *)TNodeList<ISimInstance *>::GetValue(node))->mObject;
        if (object)
            AddObjectInteractionsToMenu(object, single, false);
    }
    if (!single && !CreateMenuForGoHere(empty))
        return false;
    return _gd.mHudTarget->ShowMenu(false);
}

int FlashPiMenu::DirectControlCreateObjectMenuFromObjList(TNodeList<ISimInstance *> &objects,
                                                           bool a, bool b, bool c)
{
    if (!_globals.mPlayerPerson || objects.IsEmpty())
        return false;
    mDirectControl.field_0xc = 1;
    NLIteratorPtrType *node = objects.Head();
    bool single = objects.Head() == objects.Tail();
    if (single || !mDirectControl.field_0x0 || !mDirectControl.field_0x8) {
        cXObject *object = ((ISimInstance *)TNodeList<ISimInstance *>::GetValue(node))->mObject;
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
    return _gd.mHudTarget->ShowMenu(c);
}

void FlashPiMenu::BackedOutOfMenu()
{
    mDirectControl.Init();
    Interactor *interactor = InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    if (interactor)
        interactor->ChooseAction(0);
}

// Hands the picked action to the player's interactor, if its Sim and its object still exist.
int FlashPiMenu::ChooseAction(cXObject *object, Interaction *action, bool close)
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
    int chosen;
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

// Whether player 0's active interactor is the one of this type.
static inline bool IsInteractorActive(int type)
{
    Interactor *interactor = InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    return interactor && interactor == InteractorManager::GetSingleton()->GetPlayerInteractor(0, type);
}

#ifdef NON_MATCHING
// 1 of 87 words differs: our branch back to the top of the object loop is likely (beql), the
// game's is not, with the same xor in its delay slot. In CleanupGoHereObject the game has the
// likely one and the same source matches. Tried: five spellings of the loop, a helper that
// returns found, the camera read five ways, the interactor test as int and with an if.
// Closes the menu: the go-here object goes, and the camera returns to the mode the active
// interactor wants. The Wii always gives it mode 0.
void FlashPiMenu::Die()
{
    if (field_0x4) {
        CleanupGoHereObjectInline();
        ESimsCam *camera = _gd.GetPlayerCamera();
        if (IsInteractorActive(1))
            camera->SetMode((ESimsCam::CameraMode)2);
        else if (IsInteractorActive(0))
            camera->SetMode((ESimsCam::CameraMode)1);
        else
            camera->SetMode((ESimsCam::CameraMode)0);
        field_0x4 = 0;
    }
}
#endif

// Makes the invisible object the "go here" menu belongs to and puts it on the free tile nearest
// to where the player points.
void FlashPiMenu::CreateGoHereObjectForMenu()
{
    s16 id = 0;
    int level = 1;
    Interactor *interactor = InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    if (!interactor)
        return;
    ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(0x7c4);
    if (selector)
        id = GetObjectModule()->MakeNewOutOfWorldObject(selector, 0);
    if (!id)
        return;
    cXObject *object = GetObjectModule()->GetObjectFromID(id);
    if (!object)
        return;
    EVec3 *pos;
    if (RayInteractor::m_SingletonRayInteractor) {
        pos = &RayInteractor::m_SingletonRayInteractor->mFloorPos;
        if (pos->z == -1.0f)
            return;
    } else {
        pos = interactor->GetPosOutOfLine();
    }
    if (!pos)
        return;
    f32 y = pos->y - _globals.field_0x160;
    f32 x = pos->x - _globals.field_0x15c;
    int tileY = (int)y;
    int tileX = (int)x;
    if (y - tileY >= 0.5f)
        tileY++;
    if (x - tileX >= 0.5f)
        tileX++;
    FTilePt tile(tileY, tileX);
    FindGoodLocationParams params;
    params.SetStartLocation(tile, level);
    params.SetStayInRoom(true);
    params.SetPreferEmptyTiles(false);
    if (!_globals.mPlayerPerson->FindGoodLocation(params, &tile))
        tile.CenterOnTile();
    if (!object->CanPlace(tile, 1, 0, 0)) {
        GetObjectModule()->KillObject(id);
        mGoHereObject = 0;
        return;
    }
    object->Place(tile, 1, 0, 0);
    mGoHereObject = object;
}

extern const int MAX_INTERACTIONS; // 0x4D96F0  Wii's name
void CollectInteractionsForObject(cXObject *object, InteractionList &list, int max); // 0x34B150
const u16 *GetObjectMenuName(cXObject *object);                                       // 0x3495D8
u32 GetShaderForObject(cXObject *object, ERShader **shader);                          // 0x3260E8

// The object's interactions, as a submenu of its own unless direct control or the caller has
// one open. With b, and more than two lines (interactions named "a/b" count once for "a"), only
// the first is shown, with "more" enabled.
void FlashPiMenu::AddObjectInteractionsToMenu(cXObject *object, bool a, bool b)
{
    InteractionList list;
    CollectInteractionsForObject(object, list, MAX_INTERACTIONS);
    int lines = list.size();
    if (lines > 2) {
        BString2 groups[2];
        int groupCount = 0;
        int count = 0;
        for (InteractionList::iterator i = list.begin(); i != list.end() && count < 3; ++i) {
            const BString2 &name = ((Interaction *)i)->GetName();
            int slash = name.find('/', 1);
            if (slash != -1) {
                BString2 group = name.substr(0, slash);
                if (groupCount == 0) {
                    groups[0] = group;
                    groupCount = 1;
                    count++;
                } else if (!(groups[0] == group) && !(groups[1] == group)) {
                    if (groupCount == 1 && groups[1] != group) {
                        groups[1] = group;
                        groupCount = 2;
                    }
                    count++;
                }
            } else {
                count++;
            }
        }
        lines = count;
    }
    if (b && lines > 2) {
        list.clear();
        CollectInteractionsForObject(object, list, 1);
        _gd.mHud->mActionMenu->Set2LineMoreEnable(true);
    } else {
        _gd.mHud->mActionMenu->Set2LineMoreEnable(false);
        mDirectControl.field_0x4 = 0;
    }
    if (list.size()) {
        ERShader *shader = 0;
        u32 icon = GetShaderForObject(object, &shader);
        if (!a && !mDirectControl.field_0xc) {
            BString2 name(GetObjectMenuName(object));
            _gd.mHudTarget->AddMenu(object, name, icon, shader);
        }
        if (shader)
            shader->DelRef();
        CreateInteractionMenu(object, list);
        if (!a && !mDirectControl.field_0xc)
            _gd.mHudTarget->CompleteMenu();
    }
}
