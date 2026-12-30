#include "common/EGlobal.h"

// The pad buttons of each player cheat, six at most, then their masks. The rows the game leaves
// alone (2) and the entries it skips are zero already.
void EGlobal::InitPlayerCheats()
{
    mCheatButtons[0][0] = 0x8;
    mCheatButtons[0][1] = 0x4;
    mCheatButtons[0][2] = 0x4000;
    mCheatButtons[0][3] = 0x80;
    mCheatButtons[0][4] = 0x2;
    mCheatButtons[0][5] = 0;
    mCheatButtons[1][0] = 0x2;
    mCheatButtons[1][1] = 0x1000;
    mCheatButtons[1][2] = 0x40;
    mCheatButtons[1][3] = 0x80;
    mCheatButtons[1][4] = 0x4;
    mCheatButtons[1][5] = 0;
    mCheatButtons[3][0] = 0x10;
    mCheatButtons[3][1] = 0x4;
    mCheatButtons[3][2] = 0x4;
    mCheatButtons[3][3] = 0x8000;
    mCheatButtons[3][4] = 0x10;
    mCheatButtons[3][5] = 0;
    mCheatButtons[4][0] = 0x2000;
    mCheatButtons[4][1] = 0x4000;
    mCheatButtons[4][2] = 0x8000;
    mCheatButtons[4][3] = 0x8;
    mCheatButtons[4][4] = 0x4;
    mCheatButtons[4][5] = 0;
    mCheatButtons[5][0] = 0x40;
    mCheatButtons[5][1] = 0x10;
    mCheatButtons[5][2] = 0x4;
    mCheatButtons[5][3] = 0x4;
    mCheatButtons[5][4] = 0x80;
    mCheatButtons[5][5] = 0;
    mCheatButtons[6][0] = 0x80;
    mCheatButtons[6][1] = 0x2;
    mCheatButtons[6][2] = 0x2;
    mCheatButtons[6][3] = 0x10;
    mCheatButtons[6][4] = 0x4000;
    mCheatButtons[6][5] = 0;
    mCheatButtons[7][0] = 0x10;
    mCheatButtons[7][1] = 0x10;
    mCheatButtons[7][2] = 0x1;
    mCheatButtons[7][3] = 0x1000;
    mCheatButtons[7][4] = 0x1000;
    mCheatButtons[7][5] = 0;
    mCheatButtons[8][0] = 0x2;
    mCheatButtons[8][1] = 0x8;
    mCheatButtons[8][2] = 0x80;
    mCheatButtons[8][3] = 0x80;
    mCheatButtons[8][4] = 0x4000;
    mCheatButtons[8][5] = 0;
    mCheatButtons[9][0] = 0x40;
    mCheatButtons[9][1] = 0x10;
    mCheatButtons[9][2] = 0x1;
    mCheatButtons[9][3] = 0x80;
    mCheatButtons[9][4] = 0x8;
    mCheatButtons[9][5] = 0;
    mCheatButtons[12][0] = 0x80;
    mCheatButtons[12][1] = 0x10;
    mCheatButtons[12][2] = 0x4000;
    mCheatButtons[12][3] = 0x40;
    mCheatButtons[12][4] = 0x8000;
    mCheatButtons[12][5] = 0;
    mCheatButtons[13][0] = 0x8000;
    mCheatButtons[13][1] = 0x2000;
    mCheatButtons[13][2] = 0x80;
    mCheatButtons[13][3] = 0x2;
    mCheatButtons[13][4] = 0x80;
    mCheatButtons[13][5] = 0;
    mCheatButtons[17][0] = 0x4;
    mCheatButtons[17][1] = 0x1000;
    mCheatButtons[17][2] = 0x2;
    mCheatButtons[17][3] = 0x8000;
    mCheatButtons[17][4] = 0x10;
    mCheatButtons[17][5] = 0;

    u16 all = 0;
    for (int i = 0; i < 24; i++) {
        u16 mask = 0;
        for (int j = 0; j < 6; j++)
            mask |= mCheatButtons[i][j];
        mCheatMasks[i] = mask;
        all |= mask;
    }
    mAllCheatButtons = all;
}
