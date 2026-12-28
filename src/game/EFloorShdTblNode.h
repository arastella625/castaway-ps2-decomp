#ifndef GAME_EFLOORSHDTBLNODE_H
#define GAME_EFLOORSHDTBLNODE_H

#include "common/types.h"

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

// Wii: EFloorShdTblNode, the strips of one floor's shader. Only what PreviewTable needs.
class EFloorShdTblNode {
public:
    static int PreviewTable(); // 0x32E910
    // Wii's name; inlined on PS2.
    static inline int CheckForObjectsInFloor(const CTilePt &tile);
};

#endif
