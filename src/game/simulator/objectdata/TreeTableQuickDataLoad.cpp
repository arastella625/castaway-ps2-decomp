#include "game/simulator/core2/ResFileData.h"
#include "game/simulator/core2/iResFile.h"
#include "game/simulator/objectdata/TreeTableQuickData.h"
#include "game/simulator/objectdata/ObjectDataIDInline.h"
#include "game/simulator/objectdata/XObjLang.h"

// The game's copy is 0x25C5E0; inlined in this unit.
inline ObjectDataID &ObjectDataID::operator=(const ObjectDataID &other)
{
    field_0x0 = other.field_0x0;
    field_0x4 = other.field_0x4;
    return *this;
}

// The table with this ID in its file's quick data, with an empty cache of its entries.
int TreeTableQuickData::LoadFromDataID(const ObjectDataID &id)
{
    iResFile *file = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    if (!file)
        return 0;
    ResFileData *data = file->GetResFileData();
    if (!data)
        return 0;
    const TreeTable *table = FindRes<const TreeTable>(
        data->mTreeTables.begin(), data->mTreeTables.end(), (u16)id.GetResourceID());
    if (!table)
        return 0;
    field_0x4 = (TreeTable *)table;
    mEntryCache.clear();
    mEntryCache.resize(table->CountEntries());
    mID = id;
    return 1;
}
