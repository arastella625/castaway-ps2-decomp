#ifndef GAME_QUICKDATATABLE_H
#define GAME_QUICKDATATABLE_H

#include "common/ERQuickdata.h"

// Wii: ERQuickdata::GetTable<T>(name, &out), inlined on PS2. The out-parameter is written on
// both paths and the callers ignore the result: that leaves the game's second null test after
// the call (EGlobal::GetWantFearCategoryString, GetRelationshipTableRow), its second load of
// table->rows (EGlobal::GetLevelData, GetHouseLightingSequence), and its copy of the table into
// a second register (CasUtils::GetBodyPartTypeInfoTable). A plain GetTable call matches none.
static inline bool GetTableOut(ERQuickdata *quickdata, const char *name, const ERQTable **out)
{
    const ERQTable *table = quickdata->GetTable(name);
    if (table) {
        *out = table;
        return true;
    }
    *out = 0;
    return false;
}

// Wii: ERQuickdata::GetRow<T>(table, name, &out), inlined on PS2. The game tests the
// out-pointer before the store, even when it is a member's address
// (CasSimDescription::InitQuickdataPointers).
template <class T>
static inline void GetRowOut(ERQuickdata *quickdata, const ERQTable *table, const char *name, T **out)
{
    T *row = (T *)quickdata->GetRow(table, name);
    if (out)
        *out = row;
}

#endif
