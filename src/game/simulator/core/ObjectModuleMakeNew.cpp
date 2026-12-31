#include "game/simulator/core/ObjectModule.h"

#include "common/EGlobal.h"
#include "game/simulator/core/Commander.h"
#include "game/simulator/core/ObjDefinition.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/cXMTObject.h"
#include "game/simulator/core/cXObject.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/XObjLang.h"

// Wii: IsSingleTile and IsMasterObject, on ObjDefinition.
static inline bool IsSingleTile(const ObjDefinition *definition) { return definition->mMasterID == 0; }
static inline bool IsMasterObject(const ObjDefinition *definition)
{
    return !IsSingleTile(definition) && definition->mSubIndex == -1;
}

static inline ObjDefinition *Get(const ObjectDataObjDefinition &data) { return data.mDefinition; }
static inline ObjDefinition *Definition(const ObjSelector *selector) { return Get(selector->mObjDefinition); }

// Wii: GetNthSubSelector (ObjectFolder.cpp has the function), inlined here.
static inline ObjSelector *GetNthSubSelectorInline(ObjectFolder *folder, ObjSelector *selector, int n)
{
    ObjSelector *part = 0;
    s16 group = Definition(selector)->mMasterID;
    if (group == 0)
        return 0;
    while ((part = folder->GetNextSelector(part)) != 0) {
        if (part->TestFromSameFile(selector) && part->GetDefinition()[0xa] == group &&
            !IsMasterObject((ObjDefinition *)part->GetDefinition())) {
            if (n == 0)
                return part;
            n--;
        }
    }
    return 0;
}

// Wii's name, a static of MakeNewOutOfWorldObject there.
extern int bAsserted; // 0x4928A0

// 0x2215D0. Wii's name. A new object of the selector's type that isn't in the world yet, with all
// its parts when it takes several tiles. `ids` is 0, or one ID for each object made. The first
// object's ID, or 0.
s16 ObjectModule::MakeNewOutOfWorldObject(ObjSelector *selector, s16 *ids)
{
    s16 id = 0;
    s16 result = 0;
    selector->GetFile()->ValidFile();
    if (ids)
        id = *ids++;
    ObjDefinition *definition = Definition(selector);
    if (!IsSingleTile(definition)) {
        if (IsMasterObject(definition)) {
            bool failed = false;
            cXMTObject *first = 0;
            cXMTObject *object = 0;
            ObjSelector *part = GetObjectFolder()->GetLeadSelector(selector);
            int n = 0;
            while (part) {
                if (!first || first->GetSelector() != part) {
                    object = ConstructObject(part, first)->GetMTObject();
                    if (!object || !(s16)AddObject(object, id, false)) {
                        delete object;
                        failed = true;
                    } else {
                        object->Initialize();
                        Globs::pEORGlobals->AllocInstance(object);
                        object->JustBorn();
                        if (!first)
                            first = object;
                    }
                    if (!bAsserted && ids && !id)
                        bAsserted = 1;
                    if (id && ids)
                        id = *ids++;
                }
                part = GetNthSubSelectorInline(GetObjectFolder(), selector, n++);
            }
            if (failed || !first) {
                if (first)
                    KillOutOfWorldObject(first->GetID(), false);
            } else {
                result = first->GetID();
                first->SetData(0x29, definition->mPrice);
                object->Reset(true);
                for (object = first; object; object = object->GetNextMultiTileObject()) {
                    object->SetMiscFlag(0x80, true);
                    SetSimFlag(object->GetID(), (SimFlag)1, true);
                }
            }
        }
    } else {
        cXObject *object = ConstructObject(selector, 0);
        if (!object)
            return 0;
        result = AddObject(object, id, false);
        if (result) {
            object->Initialize();
            Globs::pEORGlobals->AllocInstance(object);
            object->JustBorn();
            object->SetMiscFlag(0x80, true);
            object->Reset(true);
            object->SetData(0x29, definition->mPrice);
            SetSimFlag(object->GetID(), (SimFlag)1, true);
        } else {
            delete object;
        }
    }
    if (result)
        GlobalDispatchInline(0x8a, result);
    return result;
}
