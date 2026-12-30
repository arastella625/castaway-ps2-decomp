#include "game/simulator/core2/cXPerson.h"

// Wii's name, spelling and all. Where The Sims 2's person data had the word that is now at an
// index; the flag isn't used.
int cXPerson::TranslasteToOldPersonDataIndex(int index, bool toOld)
{
    switch (index) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 8;
    case 3:
        return 0x13;
    case 4:
        return 0x15;
    case 5:
        return 0x16;
    case 6:
        return 0x17;
    case 7:
        return 0x19;
    case 8:
        return 0x1b;
    case 9:
        return 0x1c;
    case 10:
        return 0x1d;
    case 11:
        return 0x1e;
    case 12:
        return 0x1f;
    case 13:
        return 0x20;
    case 14:
        return 0x21;
    case 15:
        return 0x22;
    case 16:
        return 0x23;
    case 17:
        return 0x24;
    case 18:
        return 0x25;
    case 19:
        return 0x26;
    case 20:
        return 0x27;
    case 21:
        return 0x28;
    case 22:
        return 0x29;
    case 23:
        return 0x2a;
    case 24:
        return 0x2b;
    case 25:
        return 0x2c;
    case 26:
        return 0x2d;
    case 27:
        return 0x3b;
    case 28:
        return 0x3e;
    case 29:
        return 0x40;
    case 30:
        return 0x42;
    case 31:
        return 0x47;
    case 32:
        return 0x48;
    case 33:
        return 0x49;
    case 34:
        return 0x4b;
    }
    return -1;
}
