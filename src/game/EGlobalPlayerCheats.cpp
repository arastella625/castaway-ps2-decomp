#include "common/EGlobal.h"

// The pad buttons of each player cheat, six at most, then their masks. The rows the game leaves
// alone (2) and the entries it skips are zero already.
void EGlobal::InitPlayerCheats()
{
    mPlayerCheatsSequences[0][0] = 0x8;
    mPlayerCheatsSequences[0][1] = 0x4;
    mPlayerCheatsSequences[0][2] = 0x4000;
    mPlayerCheatsSequences[0][3] = 0x80;
    mPlayerCheatsSequences[0][4] = 0x2;
    mPlayerCheatsSequences[0][5] = 0;
    mPlayerCheatsSequences[1][0] = 0x2;
    mPlayerCheatsSequences[1][1] = 0x1000;
    mPlayerCheatsSequences[1][2] = 0x40;
    mPlayerCheatsSequences[1][3] = 0x80;
    mPlayerCheatsSequences[1][4] = 0x4;
    mPlayerCheatsSequences[1][5] = 0;
    mPlayerCheatsSequences[3][0] = 0x10;
    mPlayerCheatsSequences[3][1] = 0x4;
    mPlayerCheatsSequences[3][2] = 0x4;
    mPlayerCheatsSequences[3][3] = 0x8000;
    mPlayerCheatsSequences[3][4] = 0x10;
    mPlayerCheatsSequences[3][5] = 0;
    mPlayerCheatsSequences[4][0] = 0x2000;
    mPlayerCheatsSequences[4][1] = 0x4000;
    mPlayerCheatsSequences[4][2] = 0x8000;
    mPlayerCheatsSequences[4][3] = 0x8;
    mPlayerCheatsSequences[4][4] = 0x4;
    mPlayerCheatsSequences[4][5] = 0;
    mPlayerCheatsSequences[5][0] = 0x40;
    mPlayerCheatsSequences[5][1] = 0x10;
    mPlayerCheatsSequences[5][2] = 0x4;
    mPlayerCheatsSequences[5][3] = 0x4;
    mPlayerCheatsSequences[5][4] = 0x80;
    mPlayerCheatsSequences[5][5] = 0;
    mPlayerCheatsSequences[6][0] = 0x80;
    mPlayerCheatsSequences[6][1] = 0x2;
    mPlayerCheatsSequences[6][2] = 0x2;
    mPlayerCheatsSequences[6][3] = 0x10;
    mPlayerCheatsSequences[6][4] = 0x4000;
    mPlayerCheatsSequences[6][5] = 0;
    mPlayerCheatsSequences[7][0] = 0x10;
    mPlayerCheatsSequences[7][1] = 0x10;
    mPlayerCheatsSequences[7][2] = 0x1;
    mPlayerCheatsSequences[7][3] = 0x1000;
    mPlayerCheatsSequences[7][4] = 0x1000;
    mPlayerCheatsSequences[7][5] = 0;
    mPlayerCheatsSequences[8][0] = 0x2;
    mPlayerCheatsSequences[8][1] = 0x8;
    mPlayerCheatsSequences[8][2] = 0x80;
    mPlayerCheatsSequences[8][3] = 0x80;
    mPlayerCheatsSequences[8][4] = 0x4000;
    mPlayerCheatsSequences[8][5] = 0;
    mPlayerCheatsSequences[9][0] = 0x40;
    mPlayerCheatsSequences[9][1] = 0x10;
    mPlayerCheatsSequences[9][2] = 0x1;
    mPlayerCheatsSequences[9][3] = 0x80;
    mPlayerCheatsSequences[9][4] = 0x8;
    mPlayerCheatsSequences[9][5] = 0;
    mPlayerCheatsSequences[12][0] = 0x80;
    mPlayerCheatsSequences[12][1] = 0x10;
    mPlayerCheatsSequences[12][2] = 0x4000;
    mPlayerCheatsSequences[12][3] = 0x40;
    mPlayerCheatsSequences[12][4] = 0x8000;
    mPlayerCheatsSequences[12][5] = 0;
    mPlayerCheatsSequences[13][0] = 0x8000;
    mPlayerCheatsSequences[13][1] = 0x2000;
    mPlayerCheatsSequences[13][2] = 0x80;
    mPlayerCheatsSequences[13][3] = 0x2;
    mPlayerCheatsSequences[13][4] = 0x80;
    mPlayerCheatsSequences[13][5] = 0;
    mPlayerCheatsSequences[17][0] = 0x4;
    mPlayerCheatsSequences[17][1] = 0x1000;
    mPlayerCheatsSequences[17][2] = 0x2;
    mPlayerCheatsSequences[17][3] = 0x8000;
    mPlayerCheatsSequences[17][4] = 0x10;
    mPlayerCheatsSequences[17][5] = 0;

    u16 all = 0;
    for (int i = 0; i < 24; i++) {
        u16 mask = 0;
        for (int j = 0; j < 6; j++)
            mask |= mPlayerCheatsSequences[i][j];
        mPlayerCheatsMasks[i] = mask;
        all |= mask;
    }
    mAllPlayerCheatsMask = all;
}
