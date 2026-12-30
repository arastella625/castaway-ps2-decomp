#include "game/simulator/core/ObjectSaveTypeTable.h"

#include "common/ReconBuffer.h"
#include "game/simulator/core/CatalogResourceImpl.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/utility/BString.h"

// The bool each returns is the whole test, on PS2 a movn over the inverted word.
static inline bool IsSingleTile(const ObjDefinition *definition) { return definition->mMasterID == 0; }
static inline bool IsMasterObject(const ObjDefinition *definition)
{
    if (definition->mSubIndex == -1)
        return true;
    return false;
}

// Version 1 adds the two tree versions, and version 2 the object's kind.
void ObjectSaveTypeTable::DoStream(ReconBuffer *buffer, int version)
{
    s16 index;
    s16 type;
    int guid;
    int initTreeVersion = 0;
    int mainTreeVersion = 0;

    if (!buffer->IsReading()) {
        SelectorHashList &selectors = mFolder->mSelectors;
        SelectorHashIterator it;
        SelectorHashIterator end = selectors.end();
        for (it = selectors.begin(); it != end; ++it) {
            ObjSelector *selector = *it;
            if (selector->field_0x9c) {
                index = selector->field_0x9c;
                guid = selector->GetGUID();
                const ObjectDataObjDefinition &definition = selector->mObjDefinition;
                initTreeVersion = selector->GetInitTreeVersion();
                mainTreeVersion = selector->GetMainTreeVersion();
                type = definition.mDefinition->mType;
                BString name;
                if (IsSingleTile(definition.mDefinition) || IsMasterObject(definition.mDefinition))
                    name.assignDebug(selector->GetSelectorCatalogResource()->GetName());
                buffer->Recon32(&guid, 1);
                buffer->Recon32(&initTreeVersion, 1);
                buffer->Recon32(&mainTreeVersion, 1);
                buffer->Recon16(&index, 1);
                buffer->Recon16(&type, 1);
                buffer->ReconString(name);
            }
        }
        guid = 0;
        buffer->Recon32(&guid, 1);
    } else {
        buffer->Recon32(&guid, 1);
        while (guid) {
            if (version > 0) {
                buffer->Recon32(&initTreeVersion, 1);
                buffer->Recon32(&mainTreeVersion, 1);
            }
            buffer->Recon16(&index, 1);
            if (version > 1)
                buffer->Recon16(&type, 1);
            else
                type = -1;
            BString name;
            buffer->ReconString(name);
            ObjSelector *selector = mFolder->GetSelectorByGUID(guid);
            if (!selector) {
                if (type == 2)
                    mFolder->mMissingTypes.push_back(index);
            } else {
                selector->field_0x9c = index;
                if (version > 0) {
                    bool changed = false;
                    if (selector->GetInitTreeVersion() != initTreeVersion ||
                        selector->GetMainTreeVersion() != mainTreeVersion)
                        changed = true;
                    selector->SetNeedsReset(changed);
                } else {
                    selector->SetNeedsReset(selector->GetIsPerson());
                }
                mFolder->forceDataPreload(selector, true);
            }
            buffer->Recon32(&guid, 1);
        }
    }
}
