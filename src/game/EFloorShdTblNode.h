#ifndef GAME_EFLOORSHDTBLNODE_H
#define GAME_EFLOORSHDTBLNODE_H

#include "common/types.h"
#include "base/core/ENodeList.h"
#include "common/EGlobal.h"
#include "common/Vector.h"
#include "game/level/EResource.h"

class CTilePt;

// Wii: EFloorStripInfo, a run of tiles in one row with the same floor. Wii's setters are SetRow,
// SetCol0 and SetCol1; the first field's name is ours.
struct EFloorStripInfo {
    u8 mFloor; // 0x0  0xff: no floor
    u8 mRow;   // 0x1
    u8 mCol0;  // 0x2
    u8 mCol1;  // 0x3

    EFloorStripInfo()
    {
        *(u32 *)this = 0;
        mFloor = 0xff;
    }
    void SetRow(u8 row) { mRow = row; }
    void SetCol0(u8 col) { mCol0 = col; }
    void SetCol1(u8 col) { mCol1 = col; }
};

// Wii: EFloorShdTblNode, one floor's shader and its strips. The tables' names are ours.
class EFloorShdTblNode {
public:
    enum { kNumFloors = 72, kNumLists = 40 };

    EResource *mShader; // 0x0
    ENodeList mStrips;  // 0x4

    void Empty() // name ours
    {
        mStrips.RemoveAll();
        if (mShader) {
            mShader->DelRef();
            mShader = 0;
        }
    }
    static inline void EmptyTable(); // Wii: a function, inlined on PS2
    static bool m_bTableInited;      // 0x49AD94  Wii's name
    static int PreviewTable(); // 0x32E910
    // Wii's name; inlined on PS2.
    static inline int CheckForObjectsInFloor(const CTilePt &tile);
};

// Not static members: inside the class its size isn't known yet, and the compiler then reads the
// elements as unaligned.
extern EFloorShdTblNode g_floorShdNodes[EFloorShdTblNode::kNumFloors]; // 0x515330
extern ENodeList g_floorShdLists[EFloorShdTblNode::kNumLists];         // 0x5157B0

inline void EFloorShdTblNode::EmptyTable()
{
    m_bTableInited = false;
    int count = _globals.mFloorSet->size();
    for (int i = 0; i < count; i++)
        g_floorShdNodes[i].Empty();
    for (int i = 0; i < kNumLists; i++)
        g_floorShdLists[i].RemoveAll();
}

#endif
