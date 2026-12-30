#include "common/EGlobal.h"
#include "game/EMemoryMeterWin.h"
#include "game/GameData.h"
#include "game/animation/WindTree.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core2/RelMatrix.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/statemachine/ELiveMode.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ui/targets/tsc5/ActionMenu.h"

// Deletes an object, off the lot or on it. A multi-tile object goes whole: any part passes the
// call to its lead part, and that one deletes each part with single set.
void ObjectModule::KillOutOfWorldObject(s16 id, bool single)
{
    cXObject *object = GetObjectFromID(id);
    if (!object)
        return;
    if (object->mDef[0x4e]) {
        ISimInstance *instance = object->GetISimInstance();
        TreeBranchManager::GetManager()->RemoveEdithObjectInstance(instance);
    }
    ClearAwarenessOfObject(object);
    cXMTObject *part = object->GetMTObject();
    if (!single && part) {
        if (part->mFirstPart) {
            KillOutOfWorldObject(part->mFirstPart->mID, false);
        } else {
            cXMTObject *next;
            for (next = part; next; next = next->mNextPart)
                next->SetMiscFlag(0x40, true);
            while (part) {
                next = part->mNextPart;
                KillOutOfWorldObject(part->mID, true);
                part = next;
            }
        }
        return;
    }
    GlobalDispatchInline(0x83, id);
    object->SetMiscFlag(0x40, true);
    if (object == mTutorialObject)
        SetTutorialObjectOutOfLine(0);
    if (object == GetSelectedPerson()) {
        AdvanceSelectedPerson();
        if (object == GetSelectedPerson())
            Globs::pEORGlobals->SetSelectedPerson(0);
    }
    CleanupPeople(object);
    object->Cleanup(0);
    int count = object->CountObjectSlots();
    for (int i = 0; i < count; i++) {
        s16 held = object->GetObjectSlot(i)->mObjectID;
        if (held)
            KillObject(held);
    }
    object->GetContainerInline();
    object->HierSever();
    RemoveObject(object);
    if (_gd.mHud && _gd.mHud->mActionMenu && _gd.mHud->mActionMenu->GetSelectedObject() &&
        _gd.mHud->mActionMenu->GetSelectedObject() == object)
        _gd.mHud->mActionMenu->field_0x1a4 = 0;
    delete object;
    if (_gd.mLoadInfo && !_gd.mLoadInfo->field_0x20)
        GetMemoryMeterWin(&_gd)->PollMemoryLevels();
    for (cXObject *i = mFirst; i; i = i->mNext)
        i->mRelMatrix->RemoveArray(id);
    GlobalDispatchInline(0x84, id);
}
