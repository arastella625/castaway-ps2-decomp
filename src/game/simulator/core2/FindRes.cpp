#include "game/simulator/core2/ResFileData.h"
#include "game/simulator/core2/PropTableImpl.h"
#include "game/simulator/objectdata/TreeTableEntryQuickData.h"
#include "game/simulator/objectdata/TreeTableQuickData.h"

// Wii: FindRes<const T>, one binary search per table type, each emitted in the unit that
// first uses it. Written as specializations here, in one place, because the template has no
// body in the header; each table keys on its own ID field. The PS2 copies are named from the
// Wii's twelve by element size and key, and by where their callers sit:
//   core2       0x1E5E98 ObjFnData, 0x1E5F80 PropRefTable, 0x1E5FF0 AStringSet,
//               0x1E6070 SlotDescList, 0x1E6208 SndInfo, 0x1E6278 TreeTableEntry
//   core        0x257F30 AnimRefTable, 0x257FA0 CatalogData, 0x258098 FloatConstantsData
//   objectdata  0x25DAD0 TreeTable, 0x25DBB0 BehaviorConstants
//   utility     0x2641A8 WStringSet
// The same shape as the sprite table's in EGlobal.cpp: the Wii's recursion is a loop on PS2.
#define FIND_RES_BODY(T, KEY)                                                                  \
    int count = end - begin;                                                                   \
    if (count <= 0)                                                                            \
        return 0;                                                                              \
    if (count == 1) {                                                                          \
        if (begin->KEY == id)                                                                  \
            return begin;                                                                      \
        return 0;                                                                              \
    }                                                                                          \
    const T *middle = begin + count / 2;                                                       \
    count = id - middle->KEY;                                                                  \
    if (count == 0)                                                                            \
        return middle;                                                                         \
    if (count > 0)                                                                             \
        return FindRes(middle + 1, end, id);                                                   \
    return FindRes(begin, middle, id);

template <>
const ObjFnData *FindRes(const ObjFnData *begin, const ObjFnData *end, int id)
{
    FIND_RES_BODY(ObjFnData, mID)
}

template <>
const PropRefTable *FindRes(const PropRefTable *begin, const PropRefTable *end, int id)
{
    FIND_RES_BODY(PropRefTable, field_0x4)
}

template <>
const AStringSet *FindRes(const AStringSet *begin, const AStringSet *end, int id)
{
    FIND_RES_BODY(AStringSet, mID)
}

template <>
const SlotDescList *FindRes(const SlotDescList *begin, const SlotDescList *end, int id)
{
    FIND_RES_BODY(SlotDescList, mID)
}

template <>
const SndInfo *FindRes(const SndInfo *begin, const SndInfo *end, int id)
{
    FIND_RES_BODY(SndInfo, field_0x0)
}

template <>
const TreeTableEntry *FindRes(const TreeTableEntry *begin, const TreeTableEntry *end, int id)
{
    FIND_RES_BODY(TreeTableEntry, field_0x14)
}

template <>
const CatalogData *FindRes(const CatalogData *begin, const CatalogData *end, int id)
{
    FIND_RES_BODY(CatalogData, mID)
}

template <>
const AnimRefTable *FindRes(const AnimRefTable *begin, const AnimRefTable *end, int id)
{
    FIND_RES_BODY(AnimRefTable, mID)
}

template <>
const FloatConstantsData *FindRes(const FloatConstantsData *begin, const FloatConstantsData *end, int id)
{
    FIND_RES_BODY(FloatConstantsData, mID)
}

template <>
const TreeTable *FindRes(const TreeTable *begin, const TreeTable *end, int id)
{
    FIND_RES_BODY(TreeTable, mID)
}

template <>
const BehaviorConstants *FindRes(const BehaviorConstants *begin, const BehaviorConstants *end, int id)
{
    FIND_RES_BODY(BehaviorConstants, mID)
}

template <>
const WStringSet *FindRes(const WStringSet *begin, const WStringSet *end, int id)
{
    FIND_RES_BODY(WStringSet, mID)
}
